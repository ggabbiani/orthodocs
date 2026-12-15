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
#include <string_view>
#include <vector>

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

  /**
   * A syntax error found while parsing a source.
   */
  struct Diagnostic {
    enum class Source {lexer, parser};

    Source      source;
    std::string grammar;  // grammar file name (i.e. "SCADParser.g4")
    std::size_t line;     // 1-based
    std::size_t column;   // 0-based, in Unicode code points
    std::size_t length;   // in Unicode code points, 0 at end of file
    std::string message;
  };
  using Diagnostics = std::vector<Diagnostic>;

  /**
   * Parses «text» as the content of «source», collecting ALL the syntax errors
   * in «diagnostics» instead of stopping at the first one. When any PARSER
   * error is found the document is not built and nullptr is returned (lexer
   * errors just skip the offending characters).
   *
   * «source» is the «source root» relative path of the package: the text is
   * not read from it, but it names the package and resolves include/use
   * statements. This is the flavour for editors, where the text may not be
   * saved yet.
   */
  virtual Document::Owner parse(const std::filesystem::path &source, std::string_view text, Document::Id id, doc::Graph &graph, Diagnostics &diagnostics) const = 0;

  /**
   * As above, with the text read from the «source root» relative «source»
   * file (an empty text when it can't be opened).
   */
  Document::Owner parse(const std::filesystem::path &source, Document::Id id, doc::Graph &graph, Diagnostics &diagnostics) const;

  /**
   * Command line flavour: lexer errors are printed on stderr, the first parser
   * error is thrown as std::invalid_argument, the first Document::errors one
   * (i.e. a duplicate definition) as std::domain_error.
   */
  Document::Owner parse(const std::filesystem::path &source, Document::Id id, doc::Graph &graph) const;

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

  Extension(const char *writer_id,Dictionary &dict,const Vocabulary &voc, const Language *lang) : id(writer_id),_dict(&dict),_language(lang),_vocabulary(voc) {}
  virtual ~Extension() = default;

  /**
   * Returns the Markdown extension instance if the passed writer_id matches, null otherwise.
   */
  static Extension *factory(const std::string &writer_id,Dictionary &dict,const Language *lang);
  /**
   * write a set of documents using the passed dictionary for annotation cross-references
   */
  void save(const DocumentList &docs);
  /**
   * called with every document before any is written: a writer whose
   * references depend on the other documents (i.e. their headings) gathers
   * them here
   */
  virtual void prepare(const DocumentList &docs) {}
  /**
   * write a document in the concrete instance native format
   */
  virtual void save(const Document &doc) = 0;
  /**
   * write a table of contents in the concrete instance native format
   */
  virtual void save(const ToC &toc) = 0;
  /**
   * write sub-root graphs
   */
  virtual void graphs(const ToC &toc, const FileSet &dirs) = 0;

  /**
   * return the concrete reference string to the passed doc::Item
   */
  virtual std::string reference(const Item *item, const std::filesystem::path *document_source=nullptr) const = 0;

  const char * const id;

protected:
  Dictionary        *_dict;
  const Language    *_language;
  const Vocabulary  &_vocabulary; // Lexer literals

private:
};

} // namespace writer
