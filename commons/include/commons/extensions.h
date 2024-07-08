#pragma once
/*
 * writer and language extension management.
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <commons/dgraph.h>
#include <commons/document.h>
#include <commons/globals.h>
#include <commons/singleton.h>

#include <filesystem>
#include <map>
#include <string>

namespace graph {

enum class Orientation {
  Top2Bottom,
  Bottom2Top,
  Right2Left,
  Left2Right
};

class Extension {
public:
  using Builder     = Extension *(*)(std::string_view id,const ::doc::xref::Dictionary &dict);
  using Dictionary  = ::doc::xref::Dictionary;
  using Graph       = ::doc::Graph;
  using GraphOwner  = ::doc::GraphOwner;

  explicit Extension(const char *id,const Dictionary &dict) : id(id),_dict(&dict) {}
  virtual ~Extension() = default;

  /**
   * Embedded document graph writing onto client-provided stream
   */
  virtual std::string operator () (const GraphOwner &g, Orientation orient=Orientation::Right2Left) const = 0;

  /**
   * External document graph writing onto client-provided file name
   */
  virtual void operator () (const GraphOwner &g, std::filesystem::path &out) const = 0;

  /**
   * Returns the graph instance if the passed id matches, null otherwise.
   */
  static Extension *factory(const std::string &id, const Dictionary &dict);
  const char * const id;

private:
  const Dictionary  *_dict;
};

} // namespace tool

namespace language {

class Extension {
public:
  using Analysis    = ::doc::xref::Analysis;
  using Annotation  = ::doc::Annotation;
  using Builder     = Extension *(*)(std::string_view language_id);
  using Dictionary  = ::doc::xref::Dictionary;
  using Vocabulary  = ::doc::xref::Vocabulary;

  explicit Extension(const char *id) : id(id) {}
  virtual ~Extension() = default;

  /**
   * Returns the SCAD extension instance if the passed language_id matches, null otherwise.
   */
  static Extension *factory(const std::string &language_id);

  virtual Document::Owner parse(const std::filesystem::path &source, Document::Id id, doc::Graph &graph) const = 0;

  /**
   * Analyzes a document annotation for cross-references and enrich the
   * annotation with the analysis results.
   */
  virtual void analyze(Annotation &anno) const = 0;

  /**
   * returns the Lexer Vocabulary
   */
  const Vocabulary &vocabulary() const {
    return _vocabulary;
  }

  /**
   * return the source postfix
   */
  virtual const char *sourcePostfix() const = 0;

  /*
   * language-domain document graph creation
   */
  virtual doc::GraphOwner createGraph(const Document::List &docs) const = 0;

  const char * const id;

protected:
  Vocabulary _vocabulary;
};

} // namespace language

namespace writer {

class Extension {
public:
  using Dictionary    = ::doc::xref::Dictionary;
  using Document      = ::Document;
  using DocumentList  = ::Document::List;
  using Item          = ::doc::Item;
  using Language      = language::Extension;
  using ToC           = ::doc::ToC;
  using Vocabulary    = ::doc::xref::Vocabulary;

  using Builder       = Extension *(*)(std::string_view writer_id,Dictionary &dict,const Language *lang);

  Extension(const char *writer_id,Dictionary &dict,const Vocabulary &voc, const Language *lang);
  virtual ~Extension() = default;

  /**
   * Returns the Markdown extension instance if the passed writer_id matches, null otherwise.
   */
  static Extension *factory(const std::string &writer_id,Dictionary &dict,const Language *lang);
  /**
   * write a set of documents using the passed dictionary for annotation cross-references
   */
  void save(const DocumentList &docs,const doc::Graph &graph);
  /**
   * save the analytic document in the concrete native format instance
   *
   * @param doc the document to be written
   * @param graph global dependency graph
   */
  virtual void save(const Document &doc, const doc::Graph &graph) = 0;
  /**
   * write sub-root graphs (NEW)
   */
  virtual void graphs(const FileSet &dirs, const doc::Graph &graph) = 0;
  /**
   * write a table of contents in the concrete instance native format
   */
  virtual void save(const ToC &toc) = 0;
  /**
   * return the concrete reference string to the passed doc::Item
   */
  virtual std::string reference(const Item *item, const std::filesystem::path *document_source=nullptr) const = 0;

  const char * const id;

protected:
  Dictionary        *_dict;
  const Language    *_language;
  const Vocabulary  &_vocabulary; // Lexer literals
  graph::Extension  &_design;
};

} // namespace writer
