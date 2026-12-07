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

#include <algorithm>
#include <cctype>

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
  auto generic = path.generic_u8string();
  string s(generic.begin(),generic.end());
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

} // namespace lsp
