/*
 * language server unit tests
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#define BOOST_TEST_MODULE LSP unit tests
#include <boost/test/unit_test.hpp>

#include "convert.h"

#include <algorithm>

using namespace std;
using namespace lsp;

namespace fs=std::filesystem;

namespace {

// '/' separated path: generic_string() collapses the leading '//' of UNC paths
string slashed(const optional<fs::path> &path) {
  auto u8 = path->u8string();
  string s(u8.begin(),u8.end());
  replace(s.begin(),s.end(),'\\','/');
  return s;
}

}

BOOST_AUTO_TEST_CASE( ut_line ) {
  const string_view text = "first\r\nsecond\n\nlast";
  BOOST_CHECK_EQUAL(line(text,0),"first");    // CR stripped
  BOOST_CHECK_EQUAL(line(text,1),"second");
  BOOST_CHECK_EQUAL(line(text,2),"");
  BOOST_CHECK_EQUAL(line(text,3),"last");     // no terminator
  BOOST_CHECK_EQUAL(line(text,4),"");         // past the end
}

BOOST_AUTO_TEST_CASE( ut_lines ) {
  for (const string_view text: {"first\r\nsecond\n\nlast","","one\n","\r\n\n"}) {
    const auto all = lines(text);
    for (size_t i=0; i<all.size(); ++i)
      BOOST_CHECK_EQUAL(all[i],line(text,i));  // same rules as line()
    BOOST_CHECK_EQUAL(line(text,all.size()),"");  // nothing left past them
  }
  BOOST_CHECK_EQUAL(lines("first\r\nsecond\n\nlast").size(),4u);
  BOOST_CHECK_EQUAL(lines("one\n").size(),2u);  // as line(): an empty last line
}

BOOST_AUTO_TEST_CASE( ut_utf16_column ) {
  BOOST_CHECK_EQUAL(utf16Column("abc = 1;",4),4u);         // ASCII
  BOOST_CHECK_EQUAL(utf16Column("àèì = 1;",4),4u);         // 2 bytes, BMP
  BOOST_CHECK_EQUAL(utf16Column("€ = 1;",2),2u);           // 3 bytes, BMP
  BOOST_CHECK_EQUAL(utf16Column("😀 = 1;",2),3u);          // 4 bytes, surrogate pair
  BOOST_CHECK_EQUAL(utf16Column("x😀y",3),4u);
  BOOST_CHECK_EQUAL(utf16Column("abc",10),3u);              // clamped
  BOOST_CHECK_EQUAL(utf16Column("",1),0u);
}

BOOST_AUTO_TEST_CASE( ut_uri_to_path ) {
  BOOST_CHECK(!uriToPath("untitled:Untitled-1"));
  BOOST_CHECK_EQUAL(uriToPath("file:///home/user/a.scad")->generic_string(),"/home/user/a.scad");
  BOOST_CHECK_EQUAL(uriToPath("FILE:///home/user/a.scad")->generic_string(),"/home/user/a.scad");
  BOOST_CHECK_EQUAL(uriToPath("file://localhost/a.scad")->generic_string(),"/a.scad");
  BOOST_CHECK_EQUAL(uriToPath("file:///home/my%20dir/a%2Bb.scad")->generic_string(),"/home/my dir/a+b.scad");
  BOOST_CHECK_EQUAL(uriToPath("file:///home/caf%C3%A9.scad")->generic_string(),"/home/café.scad");
  BOOST_CHECK_EQUAL(uriToPath("file:///c%3A/dir/a.scad")->generic_string(),"c:/dir/a.scad");
  BOOST_CHECK_EQUAL(uriToPath("file:///C:/dir/a.scad")->generic_string(),"C:/dir/a.scad");
#if defined(_WIN32)
  // UNC paths exist only on Windows (POSIX collapses the leading '//')
  BOOST_CHECK_EQUAL(slashed(uriToPath("file://server/share/a.scad")),"//server/share/a.scad");
#endif
  BOOST_CHECK_EQUAL(uriToPath("file:///100%/a.scad")->generic_string(),"/100%/a.scad");  // invalid escape kept
}

BOOST_AUTO_TEST_CASE( ut_path_to_uri ) {
  BOOST_CHECK_EQUAL(pathToUri("/home/user/a.scad"),"file:///home/user/a.scad");
  BOOST_CHECK_EQUAL(pathToUri("/home/my dir/a+b.scad"),"file:///home/my%20dir/a%2Bb.scad");
  BOOST_CHECK_EQUAL(pathToUri("/home/café.scad"),"file:///home/caf%C3%A9.scad");
  BOOST_CHECK_EQUAL(pathToUri("c:/dir/a.scad"),"file:///c:/dir/a.scad");
#if defined(_WIN32)
  BOOST_CHECK_EQUAL(pathToUri("//server/share/a.scad"),"file://server/share/a.scad");
  BOOST_CHECK_EQUAL(slashed(uriToPath(pathToUri("//server/share/a.scad"))),"//server/share/a.scad");
#endif
  // round trip
  for (auto p: {"/home/my dir/café.scad","c:/dir/a.scad"})
    BOOST_CHECK_EQUAL(slashed(uriToPath(pathToUri(p))),p);
}

BOOST_AUTO_TEST_CASE( ut_offsets ) {
  const string_view s = "a😀è=1";   // bytes: a(1) 😀(4) è(2) =(1)
  BOOST_CHECK_EQUAL(byteOffset(s,0),0u);
  BOOST_CHECK_EQUAL(byteOffset(s,1),1u);
  BOOST_CHECK_EQUAL(byteOffset(s,3),5u);    // after the surrogate pair
  BOOST_CHECK_EQUAL(byteOffset(s,2),1u);    // in the middle of the pair
  BOOST_CHECK_EQUAL(byteOffset(s,4),7u);
  BOOST_CHECK_EQUAL(byteOffset(s,99),s.size());
  BOOST_CHECK_EQUAL(utf16Offset(s,5),3u);
  BOOST_CHECK_EQUAL(utf16Offset(s,7),4u);
  BOOST_CHECK_EQUAL(codePointOffset(s,7),3u);
}

namespace {

string identifier(string_view line, size_t at) {
  auto id = identifierAt(line,at);
  return id ? string(line.substr(id->begin,id->end-id->begin)) : "<none>";
}

}

BOOST_AUTO_TEST_CASE( ut_identifier_at ) {
  const string_view s = "x = fl_bb(size) + $fn*ñandú;";
  BOOST_CHECK_EQUAL(identifier(s,0),"x");
  BOOST_CHECK_EQUAL(identifier(s,1),"x");       // just after
  BOOST_CHECK_EQUAL(identifier(s,2),"<none>");  // '='
  BOOST_CHECK_EQUAL(identifier(s,4),"fl_bb");   // start
  BOOST_CHECK_EQUAL(identifier(s,7),"fl_bb");   // middle
  BOOST_CHECK_EQUAL(identifier(s,18),"$fn");    // on '$'
  BOOST_CHECK_EQUAL(identifier(s,20),"$fn");
  BOOST_CHECK_EQUAL(identifier(s,24),"ñandú");  // after '*', bytes
  BOOST_CHECK_EQUAL(identifier("«name»",3),"name");       // quotes excluded
  BOOST_CHECK_EQUAL(identifier("😀 x",0),"<none>");       // emoji is not a letter
  BOOST_CHECK_EQUAL(identifier("$",0),"<none>");
  BOOST_CHECK_EQUAL(identifier("",0),"<none>");
}

BOOST_AUTO_TEST_CASE( ut_file_path_at ) {
  auto path = [](string_view line, size_t at) {
    auto p = filePathAt(line,at);
    return p ? string(line.substr(p->begin,p->end-p->begin)) : "<none>";
  };
  const string_view s = "include <../a b/ñ.scad> // x";
  BOOST_CHECK_EQUAL(path(s,3),"<none>");            // keyword
  BOOST_CHECK_EQUAL(path(s,8),"../a b/ñ.scad");     // on '<'
  BOOST_CHECK_EQUAL(path(s,12),"../a b/ñ.scad");
  BOOST_CHECK_EQUAL(path(s,24),"../a b/ñ.scad");    // just after '>'
  BOOST_CHECK_EQUAL(path(s,26),"<none>");
  const string_view two = "use<a.scad>include\t<b.scad>";
  BOOST_CHECK_EQUAL(path(two,5),"a.scad");
  BOOST_CHECK_EQUAL(path(two,22),"b.scad");
  BOOST_CHECK_EQUAL(path("x = a<b && c>d;",7),"<none>");
  BOOST_CHECK_EQUAL(path("reuse <a.scad>",9),"<none>");   // not the keyword
  BOOST_CHECK_EQUAL(path("include <a.scad",10),"<none>"); // not closed
  BOOST_CHECK_EQUAL(path("<a.scad>",3),"<none>");
  BOOST_CHECK_EQUAL(path("",0),"<none>");
}

BOOST_AUTO_TEST_CASE( ut_completion_at ) {
  // the position is at '|': 's'tatement, 'e'xpression or '-' (none), then the
  // name being written
  auto at = [](string text) {
    auto pos = text.find('|');
    text.erase(pos,1);
    auto c = completionAt(text,pos);
    return string(c.context==Completion::Context::statement ? "s" : c.context==Completion::Context::expression ? "e" : "-")+text.substr(c.begin,pos-c.begin);
  };
  BOOST_CHECK_EQUAL(at("|"),"s");
  BOOST_CHECK_EQUAL(at("cu|be"),"scu");
  BOOST_CHECK_EQUAL(at("translate([1,2]) cu|"),"scu");
  BOOST_CHECK_EQUAL(at("module m(a) { x = f(a); cu|}"),"scu");
  BOOST_CHECK_EQUAL(at("x = cu| ; y"),"ecu");
  BOOST_CHECK_EQUAL(at("x = a==b ? $f|"),"e$f");
  BOOST_CHECK_EQUAL(at("if (a<=b|"),"eb");
  BOOST_CHECK_EQUAL(at("cube(si|"),"esi");
  BOOST_CHECK_EQUAL(at("cube([1,si|"),"esi");
  BOOST_CHECK_EQUAL(at("function f(a) = a+|"),"e");
  BOOST_CHECK_EQUAL(at("cube(size=\"a;\" ,ñan|"),"eñan");
  // new names
  BOOST_CHECK_EQUAL(at("module fo|"),"-fo");
  BOOST_CHECK_EQUAL(at("module m(si|"),"-si");
  BOOST_CHECK_EQUAL(at("function f(a, si|"),"-si");
  BOOST_CHECK_EQUAL(at("module m(a=si|"),"esi");
  BOOST_CHECK_EQUAL(at("for(i|"),"-i");
  BOOST_CHECK_EQUAL(at("for(i=[0:n|"),"en");
  BOOST_CHECK_EQUAL(at("let($f|"),"e$f");
  // no code
  BOOST_CHECK_EQUAL(at("// cu|"),"-");
  BOOST_CHECK_EQUAL(at("// cu\ncu|"),"scu");
  BOOST_CHECK_EQUAL(at("/* cu| */"),"-");
  BOOST_CHECK_EQUAL(at("/* cu */|"),"s");
  BOOST_CHECK_EQUAL(at("x = \"a\\\"b|"),"-");
  BOOST_CHECK_EQUAL(at("include <a/b|>"),"-");
  BOOST_CHECK_EQUAL(at("include <a\ncu|"),"scu");
  BOOST_CHECK_EQUAL(at("x = 1e|"),"-1e");
  BOOST_CHECK_EQUAL(at("x = v.x|"),"-x");
  // brackets left open
  BOOST_CHECK_EQUAL(at("module m() { cube([1,2); } cu|"),"scu");
}

BOOST_AUTO_TEST_CASE( ut_completion_path ) {
  // the 'include' or 'use' path containing '|', followed by '>' when closed
  auto at = [](string text) {
    auto pos = text.find('|');
    text.erase(pos,1);
    auto p = completionAt(text,pos).path;
    return p ? text.substr(p->begin,p->end-p->begin)+(p->closed ? ">" : "") : string("-");
  };
  BOOST_CHECK_EQUAL(at("include <|"),"");
  BOOST_CHECK_EQUAL(at("use <a/b|\ncube();"),"a/b");
  BOOST_CHECK_EQUAL(at("use <a/|  // comment"),"a/");
  BOOST_CHECK_EQUAL(at("use <|a/b.scad>"),"a/b.scad>");
  BOOST_CHECK_EQUAL(at("use\n<a|b.scad>"),"ab.scad>");
  BOOST_CHECK_EQUAL(at("use <a.scad|>"),"a.scad>");
  BOOST_CHECK_EQUAL(at("use |<a.scad>"),"-");
  BOOST_CHECK_EQUAL(at("use <a.scad>|"),"-");
  BOOST_CHECK_EQUAL(at("// use <a|"),"-");
  BOOST_CHECK_EQUAL(at("x = a<b|"),"-");
}

BOOST_AUTO_TEST_CASE( ut_completion_call ) {
  // the call an argument of which starts at '|': 'm'odule or 'f'unction, name,
  // positional arguments, '=' when already written, other named arguments
  auto at = [](string text) {
    auto pos = text.find('|');
    text.erase(pos,1);
    auto c = completionAt(text,pos).call;
    if (!c)
      return string("-");
    auto result = (c->function ? "f " : "m ")+c->name+' '+to_string(c->positional)+(c->assigned ? "=" : "");
    for (const auto &n: c->named)
      result += ' '+n;
    return result;
  };
  BOOST_CHECK_EQUAL(at("m(|"),"m m 0");
  BOOST_CHECK_EQUAL(at("m(a|)"),"m m 0");
  BOOST_CHECK_EQUAL(at("x = f(a|);"),"f f 0");
  BOOST_CHECK_EQUAL(at("m(1, \"s\", [1,2], f(1,2), |)"),"m m 4");
  BOOST_CHECK_EQUAL(at("m(a=1,b=f(c=2),3,|)"),"m m 1 a b");
  BOOST_CHECK_EQUAL(at("m(1, // one, two\n  /* a=1, */ |"),"m m 1");
  // nested calls, children
  BOOST_CHECK_EQUAL(at("m(a=f(1,|),b=2)"),"f f 1");
  BOOST_CHECK_EQUAL(at("m(f(1),|)"),"m m 1");
  BOOST_CHECK_EQUAL(at("translate([1,2]) m(|"),"m m 0");
  BOOST_CHECK_EQUAL(at("module n(x) { m(x,|"),"m m 1");
  BOOST_CHECK_EQUAL(at("module n(x=f(|"),"f f 0");
  // after the position
  BOOST_CHECK_EQUAL(at("m(|,a=1,f(b=2),c=3)"),"m m 0 a c");
  BOOST_CHECK_EQUAL(at("m(|a=1)"),"m m 0 a");
  BOOST_CHECK_EQUAL(at("m(a|=1,b=2)"),"m m 0= b");
  BOOST_CHECK_EQUAL(at("m(a=1,|\nx = 2;\nn(b=3);"),"m m 0 a");
  BOOST_CHECK_EQUAL(at("m(| n(1,b=3);"),"m m 0");
  // values, no calls
  BOOST_CHECK_EQUAL(at("m(a=|"),"-");
  BOOST_CHECK_EQUAL(at("m(1+a|"),"-");
  BOOST_CHECK_EQUAL(at("m([|"),"-");
  BOOST_CHECK_EQUAL(at("x = (|"),"-");
  BOOST_CHECK_EQUAL(at("module m(|"),"-");
  BOOST_CHECK_EQUAL(at("function f(a=1,$b|"),"-");
  BOOST_CHECK_EQUAL(at("for($b|"),"-");
  BOOST_CHECK_EQUAL(at("m(1) |"),"-");
}

BOOST_AUTO_TEST_CASE( ut_names_in ) {
  const string_view s = "a = b; // c\nd = \"e\"+f2+3g+$h;";
  auto names = [&s](size_t begin, size_t end, size_t except) {
    string result;
    for (auto n: namesIn(s,begin,end,except))
      result += string(n)+' ';
    return result;
  };
  BOOST_CHECK_EQUAL(names(0,s.size(),string_view::npos),"$h a b d f2 ");
  BOOST_CHECK_EQUAL(names(0,s.size(),5),"$h a d f2 ");  // just after 'b'
  BOOST_CHECK_EQUAL(names(4,5,string_view::npos),"b ");
}

BOOST_AUTO_TEST_CASE( ut_changed ) {
  auto c = changed("abcdef","abXYZef");
  BOOST_CHECK_EQUAL(c.begin,2u);
  BOOST_CHECK_EQUAL(c.before,4u);
  BOOST_CHECK_EQUAL(c.after,5u);
  BOOST_CHECK_EQUAL(c.old(1),1u);
  BOOST_CHECK_EQUAL(c.old(3),2u);   // inside the change
  BOOST_CHECK_EQUAL(c.old(6),5u);
  c = changed("aa","aaa");          // no overlap of head and tail
  BOOST_CHECK_EQUAL(c.begin,2u);
  BOOST_CHECK_EQUAL(c.before,2u);
  BOOST_CHECK_EQUAL(c.after,3u);
  c = changed("same","same");
  BOOST_CHECK_EQUAL(c.old(4),4u);
}

BOOST_AUTO_TEST_CASE( ut_link_xrefs ) {
  // f, m and V are known (one per kind), anything else is not
  auto resolve = [](XrefKind kind, const string &name) -> optional<string> {
    if ((kind==XrefKind::function && name=="f") || (kind==XrefKind::module && name=="m") || (kind==XrefKind::variable && name=="V"))
      return "u#"+name;
    return nullopt;
  };
  auto link = [&resolve](const string &text) {return linkXrefs(text,resolve);};
  // every kind, in a table cell too
  BOOST_CHECK_EQUAL(link("see f(), m{} and variable V"),"see [f()](u#f), [m{}](u#m) and [variable V](u#V)");
  BOOST_CHECK_EQUAL(link("| a | see m{} |"),"| a | see [m{}](u#m) |");
  // not resolved, or of another kind: left as they are
  BOOST_CHECK_EQUAL(link("g() and f{} and variable f"),"g() and f{} and variable f");
  // code spans and existing links untouched
  BOOST_CHECK_EQUAL(link("`f()` and ``m{}`` and [f()](x) but f()"),"`f()` and ``m{}`` and [f()](x) but [f()](u#f)");
  // fenced and indented code blocks untouched, lines kept
  BOOST_CHECK_EQUAL(link("f()\n```\nf()\n```\n    f()\n\tm{}\nm{}\n"),"[f()](u#f)\n```\nf()\n```\n    f()\n\tm{}\n[m{}](u#m)\n");
  BOOST_CHECK_EQUAL(link(""),"");
}

BOOST_AUTO_TEST_CASE( ut_link_images ) {
  // only 'pics/a b.png' and 'x.png' exist: the resolver receives decoded paths
  auto resolve = [](const filesystem::path &relative) -> optional<string> {
    if (relative==filesystem::path("pics/a b.png") || relative==filesystem::path("x.png"))
      return "file:///doc/"+relative.generic_string();
    return nullopt;
  };
  auto link = [&resolve](const string &text) {return linkImages(text,resolve);};
  // plain, percent-encoded, in angle brackets, with a title
  BOOST_CHECK_EQUAL(link("![a](x.png)"),"![a](file:///doc/x.png)");
  BOOST_CHECK_EQUAL(link("see ![a](pics/a%20b.png) and ![b](x.png \"t\")"),"see ![a](file:///doc/pics/a b.png) and ![b](file:///doc/x.png \"t\")");
  BOOST_CHECK_EQUAL(link("![a](<pics/a b.png>)"),"![a](file:///doc/pics/a b.png)");
  // not found, absolute, URIs, fragments: left as they are
  BOOST_CHECK_EQUAL(link("![a](missing.png) ![b](/x.png) ![c](https://h/x.png) ![d](data:x) ![e](#x)"),"![a](missing.png) ![b](/x.png) ![c](https://h/x.png) ![d](data:x) ![e](#x)");
  // links (not images), code spans, fenced and indented code blocks untouched
  BOOST_CHECK_EQUAL(link("[a](x.png) `![a](x.png)` ![a](x.png)"),"[a](x.png) `![a](x.png)` ![a](file:///doc/x.png)");
  BOOST_CHECK_EQUAL(link("```\n![a](x.png)\n```\n    ![a](x.png)\n![a](x.png)"),"```\n![a](x.png)\n```\n    ![a](x.png)\n![a](file:///doc/x.png)");
  BOOST_CHECK_EQUAL(link(""),"");
}

BOOST_AUTO_TEST_CASE( ut_encode_semantic_tokens ) {
  // out of order, two on the same line, a duplicate start
  auto data = encode({
    {2,4,3,1,0},
    {0,5,2,0,1},
    {2,0,1,3,2},
    {0,5,9,2,0}
  });
  const vector<unsigned> expected{
    0,5,2,0,1,  // first token: absolute position
    2,0,1,3,2,  // two lines below, column absolute
    0,4,3,1,0   // same line: column relative to the previous token
  };
  BOOST_CHECK_EQUAL_COLLECTIONS(data.begin(),data.end(),expected.begin(),expected.end());
  BOOST_CHECK(encode({}).empty());
}
