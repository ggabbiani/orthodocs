/*
 * extension management implementation
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <commons/bar.h>
#include <commons/extensions.h>
#include <commons/utils.h>

#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace language {

Document::Owner Extension::parse(const filesystem::path &source, Document::Id id, doc::Graph &graph, Diagnostics &diagnostics) const {
  string text;
  {
    cwd source_root(cli::srcRoot());
    ifstream is(source);  // text mode, as before: CRLF → LF on Windows
    text.assign(istreambuf_iterator<char>(is),istreambuf_iterator<char>());
  }
  return parse(source,text,id,graph,diagnostics);
}

Document::Owner Extension::parse(const filesystem::path &source, Document::Id id, doc::Graph &graph) const {
  Diagnostics diagnostics;
  auto document = parse(source,id,graph,diagnostics);
  // i.e. duplicate definitions
  if (document && !document->errors.empty())
    throw domain_error(document->errors.front());
  for (const auto &d: diagnostics) {
    if (d.source==Diagnostic::Source::lexer) {
      // same format as the ANTLR ConsoleErrorListener
      cerr << "line " << d.line << ':' << d.column << ' ' << d.message << endl;
    } else {
      ostringstream s;
      s << "Grammar(" << d.grammar << ") Line(" << d.line << ':' << d.column << ") Error(" << d.message << ')';
      throw invalid_argument(s.str());
    }
  }
  return document;
}

} // namespace language

namespace writer {

void Extension::save(const ::Document::List &docs) {
  prepare(docs);
  ::Bar bar(docs,"documents saved");
  for(const auto &doc: docs) {
    bar.status(doc->source.string());
    save(*doc);
    bar++;
  }
}

} // namespace writer
