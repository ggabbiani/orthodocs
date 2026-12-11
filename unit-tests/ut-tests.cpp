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
#include <scad/document.h>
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
      BOOST_CHECK_EQUAL(d.length,1u);   // the rejected '@'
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
  BOOST_CHECK_EQUAL(diagnostics[0].length,1u);  // the offending ';'
}

BOOST_AUTO_TEST_CASE( ut_diagnostic_length ) {
  // offending token length in code points, not in bytes
  {
    Diagnostics diagnostics;
    parse_buffer_test("unsaved.scad","x = 1 àèì;\n",diagnostics);
    BOOST_REQUIRE_EQUAL(diagnostics.size(),1u);
    BOOST_CHECK_EQUAL(diagnostics[0].column,6u);
    BOOST_CHECK_EQUAL(diagnostics[0].length,3u);
  }
  // end of file: no characters to underline
  {
    Diagnostics diagnostics;
    parse_buffer_test("unsaved.scad","x = 1",diagnostics);
    BOOST_REQUIRE_EQUAL(diagnostics.size(),1u);
    BOOST_CHECK_EQUAL(diagnostics[0].length,0u);
  }
}

namespace {

const doc::Item &item_named(const Document &document, const string &name) {
  auto i = find_if(document.index.begin(),document.index.end(),[&name](const doc::Item::Owner &item) {return item->name==name;});
  BOOST_REQUIRE(i!=document.index.end());
  return **i;
}

// checks «range» against [start_line:start_column, end_line:end_column)
void check_range(const doc::Range &range, size_t sl, size_t sc, size_t el, size_t ec) {
  BOOST_CHECK_EQUAL(range.start.line,sl);
  BOOST_CHECK_EQUAL(range.start.column,sc);
  BOOST_CHECK_EQUAL(range.end.line,el);
  BOOST_CHECK_EQUAL(range.end.column,ec);
}

}

BOOST_AUTO_TEST_CASE( ut_source_ranges ) {
  Diagnostics diagnostics;
  auto document = parse_buffer_test("ranges.scad",
    "x = 1;\n"                   // 1
    "function f(a, b=2) =\n"     // 2
    "  a + b;\n"                 // 3
    "module m(c) {}\n"           // 4
    "\xce\xb4 = 3;\n"          // 5: δ (two bytes, one code point)
    "s = \"one\n"               // 6: string spanning two lines
    "two\";\n",                 // 7
    diagnostics
  );
  BOOST_REQUIRE(diagnostics.empty());
  BOOST_REQUIRE(document);

  const auto &x = item_named(*document,"x");
  check_range(x.range,      1,0, 1,5);
  check_range(x.selection,  1,0, 1,1);

  // function on two lines with its parameters
  const auto &f = item_named(*document,"f");
  check_range(f.range,      2,0, 3,7);
  check_range(f.selection,  2,9, 2,10);
  BOOST_REQUIRE_EQUAL(f.parameters.size(),2u);
  check_range(f.parameters[0]->range,     2,11, 2,12);
  check_range(f.parameters[0]->selection, 2,11, 2,12);
  check_range(f.parameters[1]->range,     2,14, 2,17);  // "b=2", without the comma
  check_range(f.parameters[1]->selection, 2,14, 2,15);

  const auto &m = item_named(*document,"m");
  check_range(m.range,      4,0, 4,14);
  check_range(m.selection,  4,7, 4,8);
  BOOST_REQUIRE_EQUAL(m.parameters.size(),1u);
  check_range(m.parameters[0]->selection, 4,9, 4,10);

  // columns are in code points
  const auto &delta = item_named(*document,"\xce\xb4");
  check_range(delta.range,      5,0, 5,5);
  check_range(delta.selection,  5,0, 5,1);

  // the range ends on the last line of a multi-line string
  const auto &str = item_named(*document,"s");
  check_range(str.range,    6,0, 7,4);
}

BOOST_AUTO_TEST_CASE( ut_references ) {
  using Kind = doc::Reference::Kind;
  Diagnostics diagnostics;
  // 'sq' is both a function and a module
  auto document = parse_buffer_test("unsaved.scad",
    "function sq(s=1) = s*s;\n"
    "module sq(size=1) {square(size);}\n"
    "a = sq(2);\n"
    "sq(size=a);\n",
    diagnostics);
  BOOST_REQUIRE(diagnostics.empty());
  BOOST_REQUIRE(document);
  auto has = [&document](Kind kind, const string &name, size_t line, size_t column) {
    return any_of(document->references.begin(),document->references.end(),[&](const doc::Reference &r) {
      return r.kind==kind && r.name==name && r.range.start.line==line && r.range.start.column==column;
    });
  };
  BOOST_CHECK(has(Kind::function,"sq",1,9));     // function definition
  BOOST_CHECK(has(Kind::variable,"s",1,12));     // parameter
  BOOST_CHECK(has(Kind::variable,"s",1,19));     // parameter use
  BOOST_CHECK(has(Kind::module,"sq",2,7));       // module definition
  BOOST_CHECK(has(Kind::module,"square",2,19));  // built-in instantiation
  BOOST_CHECK(has(Kind::variable,"a",3,0));      // variable definition
  BOOST_CHECK(has(Kind::function,"sq",3,4));     // function call
  BOOST_CHECK(has(Kind::module,"sq",4,0));       // module instantiation
  BOOST_CHECK(has(Kind::variable,"a",4,8));      // variable use
  // named argument, with the called module
  auto arg = find_if(document->references.begin(),document->references.end(),[](const doc::Reference &r) {return r.kind==Kind::argument;});
  BOOST_REQUIRE(arg!=document->references.end());
  BOOST_CHECK_EQUAL(arg->name,"size");
  BOOST_CHECK_EQUAL(arg->callee,"sq");
  BOOST_CHECK(arg->calleeKind==Kind::module);
  BOOST_CHECK_EQUAL(arg->range.start.line,4u);
  BOOST_CHECK_EQUAL(arg->range.start.column,3u);
  // the 'size' parameter definition is not an argument
  BOOST_CHECK_EQUAL(count_if(document->references.begin(),document->references.end(),[](const doc::Reference &r) {return r.kind==Kind::argument;}),1);

  // definitions
  auto at = [&document](const string &name, size_t line, size_t column) -> const doc::Reference & {
    auto i = find_if(document->references.begin(),document->references.end(),[&](const doc::Reference &r) {
      return r.name==name && r.range.start.line==line && r.range.start.column==column;
    });
    BOOST_REQUIRE(i!=document->references.end());
    return *i;
  };
  const auto &f = at("sq",1,9);     // global function
  BOOST_CHECK(f.definition && !f.local);
  BOOST_CHECK_EQUAL(f.body.start.column,0u);
  const auto &s = at("s",1,12);     // parameter: local to its function
  BOOST_CHECK(s.definition && s.local);
  BOOST_CHECK_EQUAL(s.scope.start.line,1u);
  BOOST_CHECK_EQUAL(s.scope.start.column,0u);
  BOOST_CHECK(!at("s",1,19).definition);
  const auto &m = at("sq",2,7);     // global module
  BOOST_CHECK(m.definition && !m.local);
  BOOST_CHECK_EQUAL(m.body.start.line,2u);
  const auto &size = at("size",2,10);
  BOOST_CHECK(size.definition && size.local);
  BOOST_CHECK_EQUAL(size.scope.start.line,2u);
  BOOST_CHECK(!at("size",2,26).definition);
  const auto &a = at("a",3,0);      // global variable
  BOOST_CHECK(a.definition && !a.local);
  BOOST_CHECK(!at("sq",3,4).definition);
  BOOST_CHECK(!at("sq",4,0).definition);
}

BOOST_AUTO_TEST_CASE( ut_references_scopes ) {
  Diagnostics diagnostics;
  auto document = parse_buffer_test("unsaved.scad",
    "module outer() {\n"
    "  inner_v = 1;\n"
    "  module inner() {}\n"
    "  if (true) { b = 2; }\n"
    "}\n",
    diagnostics);
  BOOST_REQUIRE(diagnostics.empty());
  BOOST_REQUIRE(document);
  auto def = [&document](const string &name) -> const doc::Reference & {
    auto i = find_if(document->references.begin(),document->references.end(),[&](const doc::Reference &r) {return r.name==name && r.definition;});
    BOOST_REQUIRE(i!=document->references.end());
    return *i;
  };
  BOOST_CHECK(!def("outer").local);
  // visible only in the body of 'outer'
  for (auto name: {"inner_v","inner"}) {
    BOOST_CHECK(def(name).local);
    BOOST_CHECK_EQUAL(def(name).scope.start.line,1u);
    BOOST_CHECK_EQUAL(def(name).scope.start.column,15u);
    BOOST_CHECK_EQUAL(def(name).scope.end.line,5u);
  }
  // visible only in the 'if' block
  BOOST_CHECK(def("b").local);
  BOOST_CHECK_EQUAL(def("b").scope.start.line,4u);
  BOOST_CHECK_EQUAL(def("b").scope.start.column,12u);
}

BOOST_AUTO_TEST_CASE( ut_unresolved_dependencies ) {
  using Reason = scad::doc::Package::Unresolved::Reason;
  using Kind   = scad::doc::Package::Unresolved::Kind;
  Diagnostics diagnostics;
  // source root: unit-tests/errors
  auto document = parse_buffer_test("unsaved.scad",
    "include <missing.scad>\n"
    "use <../ut-tests.cpp>\n"
    "include <multiple.scad>\n",
    diagnostics);
  BOOST_REQUIRE(diagnostics.empty());
  BOOST_REQUIRE(document);
  const scad::doc::Package *pkg = nullptr;
  for (const auto &item: document->index)
    if (auto p = dynamic_cast<const scad::doc::Package*>(item.get()))
      pkg = p;
  BOOST_REQUIRE(pkg);
  BOOST_REQUIRE_EQUAL(pkg->unresolved.size(),2u);
  BOOST_CHECK_EQUAL(pkg->unresolved[0].path,"missing.scad");
  BOOST_CHECK(pkg->unresolved[0].reason==Reason::missing);
  BOOST_CHECK(pkg->unresolved[0].kind==Kind::include);
  BOOST_CHECK(pkg->unresolved[0].file.empty());
  BOOST_CHECK_EQUAL(pkg->unresolved[0].range.start.line,1u);
  BOOST_CHECK_EQUAL(pkg->unresolved[0].range.start.column,8u);   // '<'
  BOOST_CHECK_EQUAL(pkg->unresolved[1].path,"../ut-tests.cpp");
  BOOST_CHECK(pkg->unresolved[1].reason==Reason::outside);
  BOOST_CHECK(pkg->unresolved[1].kind==Kind::use);
  BOOST_CHECK(pkg->unresolved[1].file.is_absolute());
  // resolved: under the source root
  BOOST_CHECK_EQUAL(pkg->includes.count("multiple"),1u);
}

BOOST_AUTO_TEST_CASE( ut_references_values_positional ) {
  using Kind = doc::Reference::Kind;
  Diagnostics diagnostics;
  auto document = parse_buffer_test("unsaved.scad",
    "function g(p, q=[1, 2]) = p;\n"
    "x = g(y, q=z);\n"
    "module m(a, b) {}\n"
    "m(1, w);\n"
    "x = 2;\n",
    diagnostics);
  BOOST_REQUIRE(diagnostics.empty());
  BOOST_REQUIRE(document);
  auto at = [&document](const string &name, size_t line) -> const doc::Reference & {
    auto i = find_if(document->references.begin(),document->references.end(),[&](const doc::Reference &r) {return r.name==name && r.range.start.line==line;});
    BOOST_REQUIRE(i!=document->references.end());
    return *i;
  };
  // values and whole definitions
  BOOST_CHECK_EQUAL(at("q",1).value,"[1,2]");
  BOOST_CHECK_EQUAL(at("q",1).body.start.column,14u);
  BOOST_CHECK_EQUAL(at("x",2).value,"g(y,q=z)");
  BOOST_CHECK_EQUAL(at("x",2).body.end.column,13u);   // ';' excluded
  BOOST_CHECK_EQUAL(at("g",1).body.start.column,0u);
  // positional arguments
  const auto &y = at("y",2);
  BOOST_CHECK(y.kind==Kind::variable && y.callee=="g" && y.calleeKind==Kind::function);
  BOOST_CHECK_EQUAL(y.position,0);
  const auto &w = at("w",4);
  BOOST_CHECK(w.callee=="m" && w.calleeKind==Kind::module);
  BOOST_CHECK_EQUAL(w.position,1);
  BOOST_CHECK_EQUAL(at("z",2).position,-1);           // value of a named argument
  // the duplicate variable doesn't prevent the document
  BOOST_REQUIRE_EQUAL(document->errors.size(),1u);
  BOOST_CHECK(document->errors[0].find("Key «variable x» already present in document")!=string::npos);
}

BOOST_AUTO_TEST_CASE( ut_duplicate_cli ) {
  ut_fixture::srcRoot(fs::path(__FILE__).parent_path()/"errors");
  doc::Graph graph;
  // command line flavour: duplicates are still fatal, same message
  try {
    language::Extension::factory("scad")->parse("duplicate.scad",0,graph);
    BOOST_FAIL("std::domain_error expected");
  } catch(const domain_error &e) {
    BOOST_CHECK(string(e.what()).find("Key «variable x» already present in document")!=string::npos);
  }
}

BOOST_AUTO_TEST_CASE( ut_undocumented ) {
  Diagnostics diagnostics;
  auto document = parse_buffer_test("unsaved.scad",
    "//! public module\n"
    "module m() {\n"
    "  //! nested constant\n"
    "  K = 1;\n"
    "  //! nested module\n"
    "  module n(a) {}\n"
    "}\n"
    "//! private function\n"
    "function __f(\n"
    "  //! the value\n"
    "  x\n"
    ") = x;\n"
    "__V = 2;\n",
    diagnostics);
  BOOST_REQUIRE(diagnostics.empty());
  BOOST_REQUIRE(document);
  BOOST_CHECK(document->errors.empty());
  // the generated documentation is unchanged
  BOOST_CHECK(has_item(*document,"m"));
  for (const auto *name: {"K","n","__f","__V"})
    BOOST_CHECK_MESSAGE(!has_item(*document,name),name);
  // the others are kept, annotated, for the language server
  auto undocumented = [&document](const string &name) -> const doc::Item * {
    for (const auto &item: document->undocumented)
      if (item->name==name)
        return item.get();
    return nullptr;
  };
  for (const auto *name: {"K","n","__f","__V"})
    BOOST_CHECK_MESSAGE(undocumented(name),name);
  BOOST_CHECK(!undocumented("m"));
  const auto *f = undocumented("__f");
  BOOST_REQUIRE(f);
  BOOST_CHECK(f->annotation.data().find("private function")!=string::npos);
  BOOST_REQUIRE_EQUAL(f->parameters.size(),1u);
  BOOST_CHECK(f->parameters[0]->annotation.data().find("the value")!=string::npos);
  BOOST_REQUIRE(undocumented("K"));
  BOOST_CHECK(undocumented("K")->annotation.data().find("nested constant")!=string::npos);
}
