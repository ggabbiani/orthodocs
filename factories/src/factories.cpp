/*
 * extension factories implementation
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <commons/config.h>
#include <commons/extensions.h>

using namespace std;

#ifdef ODOX_LANGUAGE_SCAD
extern "C" language::Extension::Builder scad_builder;
#endif // ODOX_LANGUAGE_SCAD

#ifdef ODOX_WRITER_MARKDOWN
extern "C" writer::Extension::Builder markdown_builder;
#endif // ODOX_WRITER_MARKDOWN

#ifdef ODOX_GRAPH_MERMAID
extern "C" graph::Extension::Builder mermaid_builder;
#endif // ODOX_GRAPH_MERMAID

namespace language {

Extension *Extension::factory(const std::string &language_id) {
  #ifdef ODOX_LANGUAGE_SCAD
  if (Extension *result=scad_builder(language_id); result)
    return result;
  #endif // ODOX_LANGUAGE_SCAD

  throw domain_error("No language extension found for '"+language_id+"' id");
}

} // namespace language

namespace writer {

Extension *Extension::factory(const string &writer_id,Dictionary &dict, const language::Extension *lang) {
  #ifdef ODOX_WRITER_MARKDOWN
  if (Extension *result=markdown_builder(writer_id,dict,lang); result)
    return result;
  #endif // ODOX_WRITER_MARKDOWN

  throw domain_error("No writer extension found for '"+writer_id+"' id");
}

} // namespace writer

namespace graph {

Extension *Extension::factory(const string &id,const Dictionary &dict) {
  #ifdef ODOX_GRAPH_MERMAID
  if (Extension *result=mermaid_builder(id,dict); result)
    return result;
  throw domain_error("No graph extension found for '"+id+"' id");
  #endif // ODOX_GRAPH_MERMAID
}

} // namespace tool
