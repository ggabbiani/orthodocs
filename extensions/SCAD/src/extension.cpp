/*
 * language extension definition
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// private
#include "listener.h"
#ifdef ODOX_SCAD_VISITORS
#include "visitor.h"
#endif // ODOX_SCAD_VISITORS

// public
#include <scad/extension.h>
#include <SCADLexer.h>
#include <SCADParser.h>

// components
#include <commons/config.h>
#include <commons/globals.h>
#include <commons/utils.h>

#include <algorithm>

using namespace std;
using namespace antlr4;

namespace fs=std::filesystem;
namespace xref=::doc::xref;

namespace {

/*
 * collects every syntax error, from both lexer and parser, leaving to ANTLR the
 * error recovery
 */
class ErrorCollector : public BaseErrorListener {
public:
  using Diagnostic  = language::Extension::Diagnostic;
  using Diagnostics = language::Extension::Diagnostics;

  ErrorCollector(Diagnostic::Source source, Diagnostics &diagnostics) : _source{source}, _diagnostics{diagnostics} {}

  void syntaxError(Recognizer *recognizer, Token *offending, size_t line, size_t charPositionInLine, const string &msg, exception_ptr) override {
    _diagnostics.push_back({_source,recognizer->getGrammarFileName(),line,charPositionInLine,length(recognizer,offending),msg});
  }

private:
  /*
   * length in code points of the error: the offending token for the parser,
   * the characters rejected so far for the lexer (no token there)
   */
  static size_t length(Recognizer *recognizer, Token *offending) {
    if (offending)
      return offending->getType()==Token::EOF ? 0 : codePoints(offending->getText());
    if (auto lexer = dynamic_cast<Lexer*>(recognizer)) {
      auto start  = lexer->tokenStartCharIndex;
      auto index  = lexer->getInputStream()->index();
      return index>=start ? index-start+1 : 1;
    }
    return 1;
  }

  // UTF-8 lead bytes only
  static size_t codePoints(const string &text) {
    return count_if(text.begin(),text.end(),[](char c) {return (static_cast<unsigned char>(c) & 0xC0)!=0x80;});
  }

  Diagnostic::Source  _source;
  Diagnostics        &_diagnostics;
};

} // namespace

namespace scad {

/*
 * Identifier as a std::regex over UTF-8 bytes: ASCII letters, digits and '_',
 * plus any multi-byte sequence except the Unicode blocks made of spaces and
 * punctuation (U+0080-U+00BF, U+2000-U+2FFF, U+3000-U+303F, U+F000-U+FFFF), so
 * that quotes like «», “” or 「」 around a reference never become part of a
 * name. Every byte range lies within 0x80-0xFF, so it holds for both signed and
 * unsigned char.
 */
#define ODOX_U8_LETTER  "(?:[\\xC3-\\xDF][\\x80-\\xBF]|[\\xE0\\xE1\\xE4-\\xEE][\\x80-\\xBF]{2}|\\xE3[\\x81-\\xBF][\\x80-\\xBF]|[\\xF0-\\xF4][\\x80-\\xBF]{3})"
#define ODOX_ID         "(\\$?(?:[a-zA-Z_]|" ODOX_U8_LETTER ")(?:[a-zA-Z0-9_]|" ODOX_U8_LETTER ")*)"

const array<Extension::Slot,4> Extension::slot{{
  {"function",  [](const ::doc::Item *item) {return item->name+"()";},            regex(ODOX_ID "\\(\\)"    )},
  {"module",    [](const ::doc::Item *item) {return item->name+"{}";},            regex(ODOX_ID "\\{\\}"    )},
  {"package",   [](const ::doc::Item *item) {return item->type+' '+item->name;},  regex("package "  ODOX_ID )},
  {"variable",  [](const ::doc::Item *item) {return item->type+' '+item->name;},  regex("variable " ODOX_ID )}
}};

#undef ODOX_ID
#undef ODOX_U8_LETTER

void Extension::analyze(Annotation &anno) const {
  for_each(slot.begin(),slot.end(),[&anno,this](const Slot &sl) {
    auto &data        = anno.data();
    auto t            = data.c_str();
    auto upper_bound  = t+anno.data().length();
    cmatch match;
    while (t<upper_bound && regex_search(t, match, sl.regularExpression)) {
      auto offset   = (t-data.c_str());
      auto pos      = match.position(0)+offset;
      auto len      = (analytic::Data::Size)match.length(0);
      auto analysis = make_unique<xref::Analysis>(
        pos,                                                    // position
        len,                                                    // length
        data.substr(pos,match.length(0)),                       // token to be substituted with reference
        data.substr(match.position(1)+offset,match.length(1))   // literal to be searched for in the exclusion vocabulary
      );
      // spdlog::trace("Adding analytic data token {}",analysis->token);
      add(anno,analysis.release());
      t = data.c_str()+pos+len;
    }
  });
}

Extension::Extension() : language::Extension(ID) {
  ANTLRInputStream  in;
  SCADLexer         lexer(&in);
  auto              &vocabulary = lexer.getVocabulary();
  for(auto i=1;i<=vocabulary.getMaxTokenType();++i) {
    auto literal = vocabulary.getLiteralName(i);
    if (literal.size())
      _vocabulary.emplace(literal.substr(1,literal.length()-2));
  }
}

Document::Owner Extension::parse(const fs::path &source, string_view text, Document::Id id, ::doc::Graph &graph, Diagnostics &diagnostics) const {
  // change to source root: include/use are resolved from there
  cwd source_root(cli::srcRoot());
  ANTLRInputStream  in(text);
  SCADLexer         lexer(&in);

  CommonTokenStream tokens(&lexer);
  SCADParser        parser(&tokens);

  // error management: every syntax error is collected
  ErrorCollector    lexer_errors(Diagnostic::Source::lexer,diagnostics);
  ErrorCollector    parser_errors(Diagnostic::Source::parser,diagnostics);
  lexer.removeErrorListeners();
  lexer.addErrorListener(&lexer_errors);
  parser.removeErrorListeners();
  /*
   * parsing in two stages, as recommended by ANTLR: the SLL prediction is
   * much faster than the full LL one and enough for almost every input, but
   * can fail on valid inputs. On any failure the tokens (already lexed, so
   * no lexer error is reported twice) are parsed again with full LL and the
   * default error strategy: syntax errors are reported as before.
   */
  auto *interpreter = parser.getInterpreter<atn::ParserATNSimulator>();
  interpreter->setPredictionMode(atn::PredictionMode::SLL);
  parser.setErrorHandler(make_shared<BailErrorStrategy>());
  SCADParser::PkgContext *tree = nullptr;
  try {
    tree = parser.pkg();
  } catch (const ParseCancellationException &) {
    parser.reset();  // tokens rewound, syntax error count cleared
    interpreter->setPredictionMode(atn::PredictionMode::LL);
    parser.setErrorHandler(make_shared<DefaultErrorStrategy>());
    parser.addErrorListener(&parser_errors);
    tree = parser.pkg();
  }
  // lexer errors just skip the offending characters: the tree is still valid
  if (parser.getNumberOfSyntaxErrors())
    return nullptr;

#ifndef ODOX_SCAD_VISITORS

  // source parse listener
  Listener  listener(source,&tokens,id,graph);
  // parse tree depth-first traverse
  tree::ParseTreeWalker  walker;
  // creation of the document
  walker.walk(&listener,tree);
  return listener.releaseDocument();

#else // ODOX_SCAD_VISITORS

  Visitor visitor(source,&tokens);
  visitor.visitPkg(tree);
  return visitor.releaseDocument();

#endif // ODOX_SCAD_VISITORS
}

const char *Extension::sourcePostfix() const {
  return ".scad";
}

language::Extension *Extension::builder(string_view language_id) {
  return (language_id==ID) ? &Singleton<Extension>::instance() : nullptr;
}

} // namespace scad

extern "C" {

language::Extension::Builder scad_builder = scad::Extension::builder;

}
