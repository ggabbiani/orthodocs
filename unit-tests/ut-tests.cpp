/*
 * orthodocs unit tests
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

/**
 * Static library usage variant as from [Usage variants - 1.81.0](https://www.boost.org/doc/libs/1_81_0/libs/test/doc/html/boost_test/usage_variants.html)
 */
#define BOOST_TEST_MODULE orthodocs unit tests
#define BOOST_TEST_DYN_LINK
#include <boost/test/unit_test.hpp>

#include <commons/config.h>
#include <scad/extension.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <set>
#include <string_view>
#include <stdexcept>

using namespace boost::unit_test;
using namespace std;
namespace fs=std::filesystem;

BOOST_AUTO_TEST_CASE( factories ) {
  language::Extension *language=nullptr;
  BOOST_REQUIRE_THROW(language=language::Extension::factory("nonexistent_extension"),std::domain_error);
  BOOST_REQUIRE(language = language::Extension::factory("scad"));
  BOOST_REQUIRE(dynamic_cast<scad::Extension*>(language));
  writer::Extension::Dictionary dict;
  writer::Extension *writer=nullptr;
  BOOST_REQUIRE_THROW(writer=writer::Extension::factory("nonexistent_extension",dict,language),std::domain_error);
  BOOST_REQUIRE(writer=writer::Extension::factory("markdown",dict,language));
  BOOST_REQUIRE(dynamic_cast<writer::Extension*>(writer));
}

BOOST_AUTO_TEST_CASE( utilities ) {
  string s{" \t I'm a string with spaces \r\n"};
  BOOST_REQUIRE(trim(s)==s.substr(3).substr(0,24));
}

BOOST_AUTO_TEST_CASE( ut_datadir ) {
  auto result = cli::dataDir();
  if (const char* p = getenv(ODOX_DATADIR_ENV))
    BOOST_REQUIRE(result==fs::path(p));
  // else
  //   BOOST_REQUIRE(result==fs::path(ODOX_INSTALL_FULL_DATADIR));
  cout << __PRETTY_FUNCTION__ << ": Option::dataDir()==" << result << endl;
}

BOOST_AUTO_TEST_CASE( ut_custom_datadir ) {
  fs::path user_defined("user/defined/datadir");
  cli::dataDir.value = user_defined;
  const auto &result = cli::dataDir.value;
  BOOST_REQUIRE(result==user_defined);
  cout << __PRETTY_FUNCTION__ << ": Option::dataDir()==" << result << endl;
}

// test only access to the command line option values
struct ut_fixture {
  static void srcRoot(const fs::path &root) {
    cli::srcRoot.value = root;
  }
};

namespace {

using Diagnostic  = language::Extension::Diagnostic;
using Diagnostics = language::Extension::Diagnostics;

// parse a test source from unit-tests/errors
Document::Owner parse_error_test(const char *source, Diagnostics &diagnostics) {
  ut_fixture::srcRoot(fs::path(__FILE__).parent_path()/"errors");
  doc::Graph graph;
  return language::Extension::factory("scad")->parse(source,0,graph,diagnostics);
}

}

BOOST_AUTO_TEST_CASE( ut_syntax_errors_collected ) {
  Diagnostics diagnostics;
  auto document = parse_error_test("multiple.scad",diagnostics);
  BOOST_REQUIRE(!document);
  set<size_t> parser_lines;
  size_t      lexer_errors = 0;
  for (const auto &d: diagnostics) {
    cout << __PRETTY_FUNCTION__ << ": " << d.grammar << ' ' << d.line << ':' << d.column << ' ' << d.message << endl;
    if (d.source==Diagnostic::Source::parser)
      parser_lines.insert(d.line);
    else {
      BOOST_CHECK_EQUAL(d.grammar,"SCADLexer.g4");
      BOOST_CHECK_EQUAL(d.line,3u);
      BOOST_CHECK_EQUAL(d.column,6u);
      ++lexer_errors;
    }
  }
  // errors past the first one are collected too
  BOOST_CHECK_EQUAL(lexer_errors,1u);
  BOOST_CHECK(parser_lines.count(1));
  BOOST_CHECK(parser_lines.count(3));
  BOOST_CHECK(parser_lines.count(5));
}

BOOST_AUTO_TEST_CASE( ut_syntax_errors_lexer_only ) {
  Diagnostics diagnostics;
  auto document = parse_error_test("lexer-only.scad",diagnostics);
  // the offending character is skipped: the document is still built
  BOOST_REQUIRE(document);
  BOOST_REQUIRE_EQUAL(diagnostics.size(),1u);
  BOOST_CHECK(diagnostics[0].source==Diagnostic::Source::lexer);
}

BOOST_AUTO_TEST_CASE( ut_syntax_errors_cli ) {
  ut_fixture::srcRoot(fs::path(__FILE__).parent_path()/"errors");
  doc::Graph graph;
  // command line flavour: the first parser error is thrown, as before
  try {
    language::Extension::factory("scad")->parse("multiple.scad",0,graph);
    BOOST_FAIL("std::invalid_argument expected");
  } catch(const invalid_argument &e) {
    BOOST_CHECK_EQUAL(string(e.what()).rfind("Grammar(SCADParser.g4) Line(1:4) Error(",0),0u);
  }
}

namespace {

// parse an in-memory «text» as the content of «source» (from unit-tests/errors)
Document::Owner parse_buffer_test(const char *source, string_view text, Diagnostics &diagnostics) {
  ut_fixture::srcRoot(fs::path(__FILE__).parent_path()/"errors");
  doc::Graph graph;
  return language::Extension::factory("scad")->parse(source,text,0,graph,diagnostics);
}

bool has_item(const Document &document, const string &name) {
  return any_of(document.index.begin(),document.index.end(),[&name](const doc::Item::Owner &item) {return item->name==name;});
}

}

BOOST_AUTO_TEST_CASE( ut_parse_buffer_unsaved ) {
  Diagnostics diagnostics;
  // no such file on disk: the text is all that counts
  auto document = parse_buffer_test("unsaved.scad","x = 1;\nfunction f() = 2;\n",diagnostics);
  BOOST_REQUIRE(diagnostics.empty());
  BOOST_REQUIRE(document);
  BOOST_CHECK(has_item(*document,"x"));
  BOOST_CHECK(has_item(*document,"f"));
}

BOOST_AUTO_TEST_CASE( ut_parse_buffer_precedence ) {
  Diagnostics diagnostics;
  // multiple.scad on disk is full of errors, the buffer is not
  auto document = parse_buffer_test("multiple.scad","a = 1;\n",diagnostics);
  BOOST_CHECK(diagnostics.empty());
  BOOST_REQUIRE(document);
  BOOST_CHECK(has_item(*document,"a"));
}

BOOST_AUTO_TEST_CASE( ut_parse_buffer_errors ) {
  Diagnostics diagnostics;
  auto document = parse_buffer_test("unsaved.scad","ok = 1;\nbad = ;\n",diagnostics);
  BOOST_CHECK(!document);
  BOOST_REQUIRE_EQUAL(diagnostics.size(),1u);
  BOOST_CHECK(diagnostics[0].source==Diagnostic::Source::parser);
  BOOST_CHECK_EQUAL(diagnostics[0].line,2u);
  BOOST_CHECK_EQUAL(diagnostics[0].column,6u);
}
