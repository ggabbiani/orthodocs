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

using namespace std;
using namespace lsp;

namespace fs=std::filesystem;

BOOST_AUTO_TEST_CASE( ut_line ) {
  const string_view text = "first\r\nsecond\n\nlast";
  BOOST_CHECK_EQUAL(line(text,0),"first");    // CR stripped
  BOOST_CHECK_EQUAL(line(text,1),"second");
  BOOST_CHECK_EQUAL(line(text,2),"");
  BOOST_CHECK_EQUAL(line(text,3),"last");     // no terminator
  BOOST_CHECK_EQUAL(line(text,4),"");         // past the end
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
  BOOST_CHECK_EQUAL(uriToPath("file://server/share/a.scad")->generic_string(),"//server/share/a.scad");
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
  BOOST_CHECK_EQUAL(uriToPath(pathToUri("//server/share/a.scad"))->generic_string(),"//server/share/a.scad");
#endif
  // round trip
  for (auto p: {"/home/my dir/café.scad","c:/dir/a.scad"})
    BOOST_CHECK_EQUAL(uriToPath(pathToUri(p))->generic_string(),p);
}
