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

using namespace std;

namespace writer {

Extension::Extension(const char *writer_id,Dictionary &dict,const Vocabulary &voc, const Language *lang)
: id(writer_id),
  _dict(&dict),
  _language(lang),
  _vocabulary(voc),
  _design(*graph::Extension::factory(cli::graphType(),dict)) {
}

void Extension::save(const ::Document::List &docs, const doc::Graph &graph) {
  try {
    ::Bar bar(docs,"documents saved");
    for(const auto &doc: docs) {
      bar.status(doc->source.string());
      save(*doc,graph);
      bar++;
    }
  } catch(...) {
    indicators::show_console_cursor(true);
    throw;
  }
}

} // namespace writer
