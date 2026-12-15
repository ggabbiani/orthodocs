/*
 * GitHub heading slugs
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "github_slug.h"

#include <commons/utils.h>

#include <algorithm>

using namespace std;

namespace markdown::github {

namespace {

bool removed(char32_t cp) {
  const auto &ranges = data::removed;
  // the first range ending at or after «cp»
  auto i = lower_bound(ranges.begin(),ranges.end(),cp,[](const data::Range &r, char32_t c) {return r.last<c;});
  return i!=ranges.end() && i->first<=cp;
}

u32string lowered(char32_t cp) {
  const auto &table = data::lower;
  auto i = lower_bound(table.begin(),table.end(),cp,[](const data::Lower &l, char32_t c) {return l.cp<c;});
  return i!=table.end() && i->cp==cp ? i->lower : u32string(1,cp);
}

}

string slug(string_view text) {
  u32string result;
  for (auto cp: utf32(string(text)))
    for (auto c: lowered(cp))
      if (c==U' ')
        result.push_back(U'-');
      else if (!removed(c))
        result.push_back(c);
  return utf8(result);
}

string Slugger::unique(string_view text) {
  auto result   = slug(text);
  auto original = result;
  while (_occurrences.count(result)) {
    auto &n = _occurrences[original];
    result  = original+'-'+to_string(++n);
  }
  _occurrences.emplace(result,0);
  return result;
}

}
