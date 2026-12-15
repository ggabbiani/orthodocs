/*
 * GitHub heading slugs against github-slugger
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#define BOOST_TEST_MODULE GitHub heading slugs
#define BOOST_TEST_DYN_LINK
#include <boost/test/unit_test.hpp>

#include <markdown/github_slug.h>

#include <nlohmann/json.hpp>

#include <fstream>

using namespace std;

/*
 * every group of the vectors is a page: its headings, in order, must get the
 * slugs github-slugger gave them
 */
BOOST_AUTO_TEST_CASE(vectors) {
  ifstream in(ODOX_SLUG_VECTORS);
  BOOST_REQUIRE(in);
  auto json = nlohmann::json::parse(in);
  BOOST_TEST_MESSAGE("vectors of " << json["generator"].get<string>());
  size_t count = 0;
  for (const auto &group: json["groups"]) {
    markdown::github::Slugger slugger;
    for (const auto &vector: group) {
      auto heading  = vector[0].get<string>();
      auto expected = vector[1].get<string>();
      BOOST_TEST(slugger.unique(heading)==expected, "'" << heading << "'");
      ++count;
    }
  }
  BOOST_TEST(count>0);
}

// the slug alone has no duplicate suffix
BOOST_AUTO_TEST_CASE(no_suffix) {
  BOOST_TEST(markdown::github::slug("variable $x")=="variable-x");
  BOOST_TEST(markdown::github::slug("variable $x")=="variable-x");
}
