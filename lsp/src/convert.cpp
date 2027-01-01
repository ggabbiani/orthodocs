/*
 * conversions between the OrthoDocs model and the LSP conventions
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "convert.h"

#include <scad/extension.h>

#include <algorithm>
#include <cctype>
#include <functional>
#include <regex>
#include <tuple>
#include <vector>

using namespace std;

namespace fs=std::filesystem;

namespace {

int hex(char c) {
  if (c>='0' && c<='9') return c-'0';
  if (c>='a' && c<='f') return c-'a'+10;
  if (c>='A' && c<='F') return c-'A'+10;
  return -1;
}

string decode(string_view s) {
  string result;
  result.reserve(s.size());
  for (size_t i=0; i<s.size(); ++i) {
    int h, l;
    if (s[i]=='%' && i+2<s.size() && (h=hex(s[i+1]))>=0 && (l=hex(s[i+2]))>=0) {
      result += static_cast<char>(h*16+l);
      i += 2;
    } else
      result += s[i];
  }
  return result;
}

bool isAsciiAlnum(unsigned char c) {
  return (c>='0' && c<='9') || (c>='a' && c<='z') || (c>='A' && c<='Z');
}

bool isDrive(string_view s) {
  return s.size()>=2 && isAsciiAlnum(static_cast<unsigned char>(s[0])) && !isdigit(static_cast<unsigned char>(s[0])) && s[1]==':' && (s.size()==2 || s[2]=='/');
}

// size of the UTF-8 sequence starting with «c»
size_t sequenceSize(unsigned char c) {
  return c<0x80 ? 1 : c>=0xF0 ? 4 : c>=0xE0 ? 3 : c>=0xC0 ? 2 : 1;
}

// decodes the code point starting at byte «i» of «s»
char32_t codePointAt(string_view s, size_t i) {
  auto c    = static_cast<unsigned char>(s[i]);
  auto size = sequenceSize(c);
  if (size==1)
    return c;
  char32_t cp = c & (0xFF>>(size+1));
  for (size_t k=1; k<size && i+k<s.size(); ++k)
    cp = (cp<<6) | (static_cast<unsigned char>(s[i+k]) & 0x3F);
  return cp;
}

/*
 * identifier code points, as for the cross-references: ASCII letters, digits
 * and '_', any non-ASCII code point but the blocks of spaces and punctuation
 * (and emoji, never part of an identifier)
 */
bool isIdentifier(char32_t cp) {
  if (cp<0x80)
    return isAsciiAlnum(static_cast<unsigned char>(cp)) || cp=='_';
  return !(cp<=0xBF || (cp>=0x2000 && cp<=0x2FFF) || (cp>=0x3000 && cp<=0x303F) || (cp>=0xF000 && cp<=0xFFFF)
    || (cp>=0x1F000 && cp<=0x1FAFF));  // emoji and pictographs
}

// start of the code point preceding byte «i»
size_t previous(string_view s, size_t i) {
  do --i; while (i>0 && (static_cast<unsigned char>(s[i]) & 0xC0)==0x80);
  return i;
}

//! a piece of source code, see tokens()
struct Token {
  enum Kind {
    word,   //!< name, keyword or number
    symbol, //!< any other character, comparison operators as a whole
    opaque  //!< comment, string or file path
  };
  Kind    kind;
  size_t  begin;
  size_t  end;
  //! opaque only: the position just after the end is still inside
  bool    open;
};

/*
 * Passes the tokens of «text» to «use», until it returns false. The sources
 * with syntax errors are accepted.
 */
void tokens(string_view text, const function<bool(const Token &)> &use) {
  string_view last;  // last word, when nothing but spaces follows it
  for (size_t i=0; i<text.size(); ) {
    const auto  c = text[i];
    Token       t{Token::symbol,i,i+1,false};
    if (c==' ' || c=='\t' || c=='\r' || c=='\n') {
      ++i;
      continue;
    }
    // opaque token ending with «close», searched from «from»
    auto opaque = [&](string_view close, size_t from) {
      auto end  = text.find(close,from);
      t.kind    = Token::opaque;
      t.open    = end==string_view::npos;
      t.end     = t.open ? text.size() : end+close.size();
    };
    if (text.compare(i,2,"//")==0) {
      t = {Token::opaque,i,min(text.find('\n',i),text.size()),true};
    } else if (text.compare(i,2,"/*")==0) {
      opaque("*/",i+2);
    } else if (c=='"') {
      auto end = i+1;
      while (end<text.size() && text[end]!='"')
        end += text[end]=='\\' ? 2 : 1;
      t = {Token::opaque,i,min(end+1,text.size()),end>=text.size()};
    } else if (c=='<' && (last=="include" || last=="use")) {
      // a path not closed ends with its line
      auto end = min(text.find_first_of(">\n",i),text.size());
      t.kind  = Token::opaque;
      t.open  = end==text.size() || text[end]=='\n';
      t.end   = t.open ? end : end+1;
    } else if (c=='$' || isIdentifier(codePointAt(text,i))) {
      t.kind = Token::word;
      t.end  = i+sequenceSize(static_cast<unsigned char>(c));
      while (t.end<text.size() && isIdentifier(codePointAt(text,t.end)))
        t.end += sequenceSize(static_cast<unsigned char>(text[t.end]));
    } else if (string_view("=!<>").find(c)!=string_view::npos && i+1<text.size() && text[i+1]=='=')
      t.end = i+2;
    t.end = min(t.end,text.size());
    if (!use(t))
      return;
    last  = t.kind==Token::word ? text.substr(t.begin,t.end-t.begin) : string_view();
    i     = t.end;
  }
}

/*
 * Adds to «call» what follows byte offset «at», «written» when a name is
 * being written there. The call may not be closed yet: the first token that can't belong to it ends the search.
 */
void following(string_view text, size_t at, bool written, lsp::Completion::Call &call) {
  size_t      depth = 0;
  size_t      size  = written ? 1 : 0;  // tokens of the current argument
  bool        next  = true;
  string_view last;
  string      name;       // of the current argument, added when it ends
  auto end = [&] {
    if (!name.empty())
      call.named.insert(name);
    name.clear();
  };
  tokens(text,[&](const Token &t) {
    // the name at the position included
    if (t.end<=at || (t.kind==Token::word && t.begin<at))
      return true;
    const auto s = text.substr(t.begin,t.end-t.begin);
    if (t.kind==Token::opaque && s.front()!='"')
      return true;
    if (written && next && s=="=")
      call.assigned = true;
    next = false;
    // an assignment after a call left open is not an argument
    if (s==";" || s=="{" || s=="}") {
      name.clear();
      return false;
    }
    if (s=="(" || s=="[")
      ++depth;
    else if (s==")" || s=="]") {
      if (!depth--)
        return false;
    } else if (!depth && s==",") {
      end();
      size = 0;
    } else if (!depth) {
      if (s=="=" && size==1 && !last.empty())
        name = last;
      ++size;
    }
    last = depth || s=="," ? string_view() : s;
    return true;
  });
  end();
}

/*
 * Returns the Markdown «text» with every line outside fenced and indented
 * code blocks passed to «prose» (that can change it).
 */
string proseLines(string_view text, const function<void(string &line)> &prose) {
  string  result;
  bool    fenced = false;
  size_t  begin  = 0;
  while (begin<=text.size()) {
    auto end  = text.find('\n',begin);
    auto last = end==string_view::npos;
    string line(text.substr(begin,last ? string_view::npos : end-begin));
    auto first = line.find_first_not_of(" \t");
    bool fence = first!=string::npos && (line.compare(first,3,"```")==0 || line.compare(first,3,"~~~")==0);
    // indented code block: 4 spaces or a tab
    bool indented = line.rfind("    ",0)==0 || line.rfind("\t",0)==0;
    if (fence)
      fenced = !fenced;
    else if (!fenced && !indented)
      prose(line);
    result += line;
    if (last)
      break;
    result += '\n';
    begin = end+1;
  }
  return result;
}

// the [begin,end) ranges of the code spans in «line»
vector<pair<size_t,size_t>> codeSpans(const string &line) {
  static const regex span{R"((`+)[^`]*?\1)"};
  vector<pair<size_t,size_t>> result;
  for (sregex_iterator i(line.begin(),line.end(),span),e; i!=e; ++i)
    result.emplace_back(i->position(0),i->position(0)+i->length(0));
  return result;
}

} // namespace

namespace lsp {

string_view line(string_view text, size_t line) {
  size_t begin = 0;
  for (; line; --line) {
    auto nl = text.find('\n',begin);
    if (nl==string_view::npos)
      return {};
    begin = nl+1;
  }
  auto end    = text.find('\n',begin);
  auto result = text.substr(begin,end==string_view::npos ? string_view::npos : end-begin);
  if (!result.empty() && result.back()=='\r')
    result.remove_suffix(1);
  return result;
}

vector<string_view> lines(string_view text) {
  vector<string_view> result;
  for (size_t begin=0;;) {
    auto end  = text.find('\n',begin);
    auto line = text.substr(begin,end==string_view::npos ? string_view::npos : end-begin);
    if (!line.empty() && line.back()=='\r')
      line.remove_suffix(1);
    result.push_back(line);
    if (end==string_view::npos)
      break;
    begin = end+1;
  }
  return result;
}

size_t utf16Column(string_view line, size_t codepoints) {
  size_t units = 0;
  for (size_t i=0; i<line.size() && codepoints; --codepoints) {
    auto c    = static_cast<unsigned char>(line[i]);
    auto size = c<0x80 ? 1 : c>=0xF0 ? 4 : c>=0xE0 ? 3 : c>=0xC0 ? 2 : 1;
    units += size==4 ? 2 : 1;
    i     += size;
  }
  return units;
}

size_t byteOffset(string_view line, size_t utf16) {
  size_t i = 0;
  while (i<line.size() && utf16) {
    auto size = sequenceSize(static_cast<unsigned char>(line[i]));
    auto units = size==4 ? 2u : 1u;
    if (units>utf16)
      break;  // in the middle of a surrogate pair
    utf16 -= units;
    i     += size;
  }
  return min(i,line.size());
}

size_t utf16Offset(string_view line, size_t bytes) {
  size_t units = 0;
  for (size_t i=0; i<line.size() && i<bytes; ) {
    auto size = sequenceSize(static_cast<unsigned char>(line[i]));
    units += size==4 ? 2 : 1;
    i     += size;
  }
  return units;
}

size_t codePointOffset(string_view line, size_t bytes) {
  size_t cps = 0;
  for (size_t i=0; i<line.size() && i<bytes; i+=sequenceSize(static_cast<unsigned char>(line[i])))
    ++cps;
  return cps;
}

optional<Identifier> identifierAt(string_view line, size_t at) {
  at = min(at,line.size());
  // on the '$' of a special variable
  if (at<line.size() && line[at]=='$')
    ++at;
  // the cursor may be just after the identifier
  auto begin = at;
  auto end   = at;
  while (end<line.size() && isIdentifier(codePointAt(line,end)))
    end += sequenceSize(static_cast<unsigned char>(line[end]));
  while (begin>0) {
    auto prev = previous(line,begin);
    if (!isIdentifier(codePointAt(line,prev)))
      break;
    begin = prev;
  }
  if (begin>0 && line[begin-1]=='$')
    --begin;
  if (begin==end || (line[begin]=='$' && begin+1==end))
    return nullopt;
  return Identifier{begin,end};
}

optional<Identifier> filePathAt(string_view line, size_t at) {
  for (size_t open=line.find('<'); open!=string_view::npos; open=line.find('<',open+1)) {
    // the keyword before '<', a whole word
    auto blank = line.substr(0,open).find_last_not_of(" \t");
    if (blank==string_view::npos)
      continue;
    auto word = identifierAt(line.substr(0,blank+1),blank+1);
    if (!word)
      continue;
    auto keyword = line.substr(word->begin,word->end-word->begin);
    if (keyword!="include" && keyword!="use")
      continue;
    // as the lexer: any character but tab and '>'
    auto close = line.find_first_of("\t>",open+1);
    if (close==string_view::npos || line[close]!='>')
      continue;
    if (at>=open && at<=close+1)
      return Identifier{open+1,close};
    open = close;
  }
  return nullopt;
}

Completion completionAt(string_view text, size_t at) {
  using Context = Completion::Context;
  at = min(at,text.size());
  // the open brackets, the file level being the first
  struct Level {
    char  bracket;
    bool  naming;   // parameters of a definition, variables of 'let' and 'for'
    bool  value;    // after '=' up to ';'
    // '(' of a call only
    string_view         callee      = {};
    bool                function    = false;
    // arguments: tokens of the current one, if it is named, the ones given
    size_t              size        = 0;
    bool                assigned    = false;
    size_t              positional  = 0;
    vector<string_view> named       = {};
  };
  vector<Level> levels{{'{',false,false}};
  string_view   last, previous; // the last two tokens
  Completion    result{Context::none,at,nullopt,nullopt};
  bool          opaque = false;
  tokens(text,[&](const Token &t) {
    if (t.begin>=at)
      return false;
    const auto s = text.substr(t.begin,t.end-t.begin);
    if (t.kind==Token::opaque) {
      opaque = at<t.end || (t.open && at==t.end);
      if (opaque && s.front()=='<')
        result.path = Completion::Path{t.begin+1,t.open ? at : t.end-1,!t.open};
      // a string is a value, comments and paths are not tokens of the code
      if (s.front()=='"') {
        previous  = last;
        last      = s;
        ++levels.back().size;
      }
      return !opaque;
    }
    if (t.kind==Token::word && at<=t.end) {
      result.begin = t.begin;
      return false;
    }
    if (s==",") {
      auto &level = levels.back();
      if (level.size && !level.assigned)
        ++level.positional;
      level.size      = 0;
      level.assigned  = false;
    } else if (s=="=" && levels.back().size==1) {
      levels.back().assigned = true;
      levels.back().named.push_back(last);
    } else if (s!=")" && s!="]" && s!="}")
      ++levels.back().size;
    if (s=="(") {
      const auto  definition  = [](string_view w) {return w=="module" || w=="function";};
      const auto  &outer      = levels.back();
      Level       level{'(',definition(previous) || last=="function" || last=="let" || last=="for",false};
      // after a name, the keywords included: they are never found as callee
      if (!level.naming && previous!="." && !last.empty() && (last.front()=='$' || isIdentifier(codePointAt(last,0)))) {
        level.callee    = last;
        level.function  = outer.bracket!='{' || outer.value;
      }
      levels.push_back(level);
    } else if (s=="[" || s=="{")
      levels.push_back({s.front(),false,false});
    else if (s==")" || s=="]" || s=="}") {
      // brackets left open inside are closed too
      const auto open = s==")" ? '(' : s=="]" ? '[' : '{';
      auto i = levels.size()-1;
      while (i>0 && levels[i].bracket!=open)
        --i;
      if (i>0)
        levels.resize(i);
      if (open=='{')
        levels.back().value = false;
    } else if (s=="=")
      levels.back().value = true;
    else if (s==";")
      levels.back().value = false;
    previous  = last;
    last      = s;
    return true;
  });
  const auto  word  = text.substr(result.begin,at-result.begin);
  const auto  &level= levels.back();
  if (opaque || last=="." || last=="module" || last=="function" || (!word.empty() && word.front()>='0' && word.front()<='9'))
    return result;
  if (level.bracket!='{') {
    // a new name, but a special variable can be an existing one
    if (level.naming && (last=="(" || last==",") && (word.empty() || word.front()!='$'))
      return result;
    result.context = Context::expression;
    if (!level.callee.empty() && level.size==0) {
      result.call = Completion::Call{string(level.callee),level.function,level.positional,{level.named.begin(),level.named.end()},false};
      following(text,at,!word.empty(),*result.call);
    }
  } else
    result.context = level.value ? Context::expression : Context::statement;
  return result;
}

set<string_view> namesIn(string_view text, size_t begin, size_t end, size_t except) {
  set<string_view> result;
  tokens(text,[&](const Token &t) {
    if (t.begin>=end)
      return false;
    const auto digit = text[t.begin]>='0' && text[t.begin]<='9';
    if (t.kind==Token::word && t.end>begin && !digit && !(t.begin<=except && except<=t.end))
      result.insert(text.substr(t.begin,t.end-t.begin));
    return true;
  });
  return result;
}

size_t Change::old(size_t offset) const {
  return offset<=begin ? offset : offset>=after ? offset-after+before : begin;
}

Change changed(string_view before, string_view after) {
  const auto size = min(before.size(),after.size());
  size_t begin = 0;
  while (begin<size && before[begin]==after[begin])
    ++begin;
  size_t tail = 0;
  while (tail<size-begin && before[before.size()-1-tail]==after[after.size()-1-tail])
    ++tail;
  return {begin,before.size()-tail,after.size()-tail};
}

optional<fs::path> uriToPath(string_view uri) {
  constexpr string_view scheme = "file://";
  if (uri.size()<scheme.size() || !equal(scheme.begin(),scheme.end(),uri.begin(),[](char a, char b) {return a==(b>='A' && b<='Z' ? b-'A'+'a' : b);}))
    return nullopt;
  auto rest       = uri.substr(scheme.size());
  auto slash      = rest.find('/');
  auto authority  = decode(rest.substr(0,slash));
  auto path       = slash==string_view::npos ? string("/") : decode(rest.substr(slash));
  if (!authority.empty() && authority!="localhost")
    return fs::path("//"+authority+path);  // UNC
  // '/c:/dir' → 'c:/dir'
  if (isDrive(string_view(path).substr(1)))
    path.erase(0,1);
  return fs::path(path);
}

string pathToUri(const fs::path &path) {
  // not generic_u8string(): libstdc++ collapses the leading '//' of UNC paths
  auto native = path.u8string();
  string s(native.begin(),native.end());
  replace(s.begin(),s.end(),'\\','/');
  string result = "file://";
  if (s.rfind("//",0)==0) {  // UNC: '//host/share' → 'file://host/share'
    s.erase(0,2);
  } else if (isDrive(s)) {
    result += '/';
  }
  static const char digits[] = "0123456789ABCDEF";
  for (auto ch: s) {
    auto c = static_cast<unsigned char>(ch);
    if (isAsciiAlnum(c) || c=='-' || c=='.' || c=='_' || c=='~' || c=='/' || c==':')
      result += ch;
    else {
      result += '%';
      result += digits[c>>4];
      result += digits[c&0xF];
    }
  }
  return result;
}

string linkXrefs(string_view text, const XrefResolver &resolve) {
  using Extension = scad::Extension;
  static const pair<XrefKind,const regex*> kinds[] = {
    {XrefKind::function,  &Extension::slot[Extension::TYPE_FUNCTION].regularExpression},
    {XrefKind::module,    &Extension::slot[Extension::TYPE_MODULE].regularExpression},
    {XrefKind::variable,  &Extension::slot[Extension::TYPE_VARIABLE].regularExpression}
  };
  static const regex link{R"(\[[^\]]*\]\([^)]*\))"};

  return proseLines(text,[&](string &line) {
    // ranges not to be touched in a line: code spans and existing links
    auto skip = codeSpans(line);
    for (sregex_iterator i(line.begin(),line.end(),link),e; i!=e; ++i)
      skip.emplace_back(i->position(0),i->position(0)+i->length(0));
    // [position,length,kind,name], not overlapping
    vector<tuple<size_t,size_t,XrefKind,string>> refs;
    auto free = [&](size_t b, size_t e) {
      for (const auto &[sb,se]: skip)
        if (b<se && sb<e)
          return false;
      for (const auto &[rb,rl,k,n]: refs)
        if (b<rb+rl && rb<e)
          return false;
      return true;
    };
    for (const auto &[kind,re]: kinds)
      for (sregex_iterator i(line.begin(),line.end(),*re),e; i!=e; ++i) {
        size_t b = i->position(0), l = i->length(0);
        if (free(b,b+l))
          refs.emplace_back(b,l,kind,(*i)[1].str());
      }
    sort(refs.begin(),refs.end());
    string linked;
    size_t pos = 0;
    for (const auto &[b,l,kind,name]: refs) {
      auto target = resolve(kind,name);
      if (!target)
        continue;
      linked += line.substr(pos,b-pos)+"["+line.substr(b,l)+"]("+*target+")";
      pos = b+l;
    }
    line = linked+line.substr(pos);
  });
}

string linkImages(string_view text, const ImageResolver &resolve) {
  // ![alt](destination "title"): destination plain or in angle brackets
  static const regex image{R"(!\[[^\]]*\]\(\s*(<[^>]*>|[^\s)]+))"};
  // absolute paths, fragments and URIs ('scheme:')
  static const regex absolute{R"(^(?:[/\\#]|[A-Za-z][A-Za-z0-9+.-]*:))"};

  return proseLines(text,[&](string &line) {
    auto skip = codeSpans(line);
    string linked;
    size_t pos = 0;
    for (sregex_iterator i(line.begin(),line.end(),image),e; i!=e; ++i) {
      size_t b = i->position(1), l = i->length(1);
      if (any_of(skip.begin(),skip.end(),[&](const auto &s) {return b<s.second && s.first<b+l;}))
        continue;
      auto destination = (*i)[1].str();
      if (destination.front()=='<')
        destination = destination.substr(1,destination.size()-2);
      if (destination.empty() || regex_search(destination,absolute))
        continue;
      auto target = resolve(fs::path(decode(destination)));
      if (!target)
        continue;
      linked += line.substr(pos,b-pos)+*target;
      pos = b+l;
    }
    line = linked+line.substr(pos);
  });
}

vector<unsigned> encode(vector<SemanticToken> tokens) {
  auto at = [](const SemanticToken &t) {return tie(t.line,t.column);};
  stable_sort(tokens.begin(),tokens.end(),[&at](const SemanticToken &a, const SemanticToken &b) {return at(a)<at(b);});
  vector<unsigned> result;
  const SemanticToken *previous = nullptr;
  for (const auto &t: tokens) {
    if (previous && at(*previous)==at(t))
      continue;
    auto line   = previous ? t.line-previous->line : t.line;
    auto column = previous && line==0 ? t.column-previous->column : t.column;
    result.insert(result.end(),{
      static_cast<unsigned>(line),
      static_cast<unsigned>(column),
      static_cast<unsigned>(t.length),
      t.type,
      t.modifiers
    });
    previous = &t;
  }
  return result;
}

} // namespace lsp
