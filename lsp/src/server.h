#pragma once
/*
 * OrthoDocs language server
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "convert.h"
#include "transport.h"

#include <commons/extensions.h>
#include <scad/document.h>

#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <vector>
#include <string>

namespace lsp {

/**
 * Dispatches LSP messages: lifecycle (initialize, initialized, shutdown and
 * exit), text document synchronization (full) publishing the syntax errors
 * of every open document, document outline (textDocument/documentSymbol),
 * documentation on hover (textDocument/hover), go to definition
 * (textDocument/definition) and completion (textDocument/completion).
 */
class Server {
public:
  /**
   * «libraries»: the directories searched, in order, for the include/use
   * files not found relative to the including file (as OpenSCAD does with
   * OPENSCADPATH and its library directories)
   *
   * «builtins»: the OpenSCAD built-ins file read in place of the compiled in
   * lsp/builtins/builtins.scad (tests)
   */
  explicit Server(Transport &transport, std::vector<std::filesystem::path> libraries={}, const std::optional<std::filesystem::path> &builtins={});

  /**
   * processes messages until 'exit' or end of input; returns the process exit
   * code: 0 when 'shutdown' was received before, 1 otherwise.
   */
  int run();

private:
  // JSON-RPC and LSP error codes
  enum ErrorCode {
    ParseError            = -32700,
    InvalidRequest        = -32600,
    MethodNotFound        = -32601,
    InternalError         = -32603,
    ServerNotInitialized  = -32002
  };

  void dispatch(const json &message);
  void reply(const json &id, const json &result);
  void error(const json &id, int code, const std::string &message);

  json initialize(const json &params);

  // text document synchronization
  void didOpen(const json &params);
  void didChange(const json &params);
  void didClose(const json &params);

  // language features
  json documentSymbol(const json &params) const;
  json hover(const json &params);
  json definition(const json &params);
  json semanticTokens(const json &params);
  /**
   * the names that can be written at a position: the parameters of the call
   * not given yet, the definitions visible there, the keywords and the names
   * of the text changed after the last valid document. Their documentation is added by completionResolve(), for the
   * item selected only.
   */
  json completion(const json &params);
  json completionResolve(json item);
  /**
   * the files and directories that can continue the 'include' or 'use' path
   * «path» of the document «uri», searched as OpenSCAD does
   */
  json pathCompletion(const std::string &uri, std::string_view text, const Completion::Path &path, std::size_t at, std::size_t row) const;

  //! a definition a name refers to
  struct Target {
    const Document        *document;
    //! the definition reference (name position), or what gives a value to a
    //! special variable with no definition, see dynamic()
    const doc::Reference  *definition;
    //! the item with its annotation, if any
    const doc::Item       *item   = nullptr;
    //! the documented parameter and its function or module, if any
    const doc::Parameter  *param  = nullptr;
    const doc::Item       *owner  = nullptr;
  };
  struct Resolution {
    //! the name under the cursor (LSP range)
    json                  range;
    std::vector<Target>   targets;
    //! what the grammar says about the name (nullptr when not known)
    const doc::Reference  *ref = nullptr;
  };

  /**
   * resolves the name at the position of a textDocument/* request as
   * OpenSCAD does: local definitions visible at that point (innermost first),
   * then the global ones of the document, of its include closure and - for
   * functions and modules only - of the used packages. For the special
   * variables see also dynamic().
   */
  std::optional<Resolution> resolve(const json &params);

  /**
   * the definitions named «name» of one of «kinds» (tried in order) visible
   * at «cursor» of «current»
   */
  std::vector<Target> lookup(const Document *current, const std::string &name, const std::vector<doc::Reference::Kind> &kinds, const doc::Position &cursor);

  //! the parameters of a function or module, in the order of its definition
  static std::vector<const doc::Reference*> parameters(const Target &callee);

  //! the function or module of the last completion inside a call
  std::vector<Target> callee();

  //! Markdown documentation of «targets», the same text once
  std::string describe(const std::vector<Target> &targets);

  /**
   * where the special variable «name» can get its value from, when lookup()
   * finds nothing: '$' variables have a dynamic scope, so the value depends on
   * the caller. Every definition in «current», in its include closure and in
   * the used packages or, when there is none, every value given to it by a
   * named argument, a 'let' or a 'for'. Empty for any other name.
   */
  std::vector<Target> dynamic(const Document *current, const std::string &name);

  //! cross-reference targets of the annotations of «document»: its global definitions
  XrefResolver xrefs(const Document *document);
  /*
   * the images of the annotations of «document»: relative to its page under
   * --doc-root (none without it, or for documents outside the source root)
   */
  ImageResolver images(const Document *document) const;

  //! «definition» of «document» with its documentation, when available
  static Target target(const Document *document, const doc::Reference *definition);

  //! text and URI of a document, open or dependency
  const std::string *text(const Document *document) const;
  std::string uri(const Document *document) const;

  /**
   * the last valid document of the «source root» relative «source» package:
   * from the editor when open (unsaved text), from the disk otherwise,
   * parsed again only when modified; nullptr when not available
   */
  const Document *dependency(const std::filesystem::path &source);

  /**
   * the source (see source()) of an include/use not resolved by the parser:
   * the file outside the source root, or the first match in the library
   * directories; nullopt when not found anywhere
   */
  std::optional<std::filesystem::path> library(const scad::doc::Package::Unresolved &unresolved);

  //! the first regular file «path» of the library directories, canonical
  std::optional<std::filesystem::path> searchLibraries(const std::string &path) const;

  /**
   * definition of the file of an 'include' or 'use' (see filePathAt()): the
   * file itself, searched next to the document, then in the library
   * directories. nullopt when the position is not on such a path, null when
   * the file doesn't exist.
   */
  std::optional<json> fileDefinition(const json &params) const;

  /**
   * appends to «closure» «document» and every document it includes,
   * directly or not (OpenSCAD 'include <...>')
   */
  void includes(const Document *document, std::vector<const Document*> &closure);

  /**
   * the documents where names used in «document» are searched, in order, as
   * OpenSCAD does: «document» and its include closure, then - for functions
   * and modules only («callables») - the used packages with their includes
   */
  std::vector<const Document*> scope(const Document *document, bool callables);

  /**
   * parses the open document «uri» and publishes its diagnostics
   */
  void analyze(const std::string &uri);

  /**
   * semantic diagnostics of a document parsed without errors from the text
   * split in «lines»:
   * unknown modules and functions (warnings), unresolved include/use
   * (information). Unknown names are not reported when a dependency is
   * missing, unresolved or has syntax errors.
   */
  json semantic(const Document *document, const std::vector<std::string_view> &lines);

  //! global names visible from a document
  struct Names {
    std::set<std::string,std::less<>> functions;
    std::set<std::string,std::less<>> modules;
    //! possibly holding a function literal: globals and any one of the document
    std::set<std::string,std::less<>> variables;
    //! a dependency is missing, unresolved or has syntax errors
    bool                              incomplete = false;
  };
  Names names(const Document *document);

  /**
   * the OpenSCAD built-ins, parsed at the first call (the source root is
   * known after 'initialize'): one empty definition per built-in variable,
   * function and module, the last document of every scope(), so that any
   * other definition takes their place. nullptr if they can't be parsed.
   */
  const Document *builtins();
  void publish(const std::string &uri, const json &diagnostics, const json &version=nullptr);

  /**
   * the path passed to the parser for «uri»: «source root» relative when
   * inside it, absolute when outside, a dummy name for non 'file:' URIs
   */
  static std::filesystem::path source(const std::string &uri);

  struct TextDocument {
    std::string     text;
    json            version;
    //! the last document built without syntax errors (nullptr if none)
    Document::Owner document;
    //! the text «document» was built from
    std::string     validText;
    //! source path, computed once (see source())
    std::filesystem::path source;
    //! «document» was built from the current «text»
    bool                  valid = false;
  };

  Transport                           &_transport;
  const language::Extension           *_language;
  std::map<std::string,TextDocument>  _documents;

  //! packages not open in the editor, parsed from the disk
  struct Dependency {
    std::filesystem::file_time_type time;
    std::string                     text;
    Document::Owner                 document;
  };
  std::map<std::filesystem::path,Dependency> _dependencies;
  //! dependencies whose modification time was checked by the current scope()
  std::set<std::filesystem::path>             _checked;
  //! library directories, see Server()
  std::vector<std::filesystem::path>          _libraries;
  //! library lookups (path as written) done since the last clear of _checked
  std::map<std::string,std::optional<std::filesystem::path>,std::less<>> _found;
  //! the last scope() met a missing, unresolved or invalid dependency
  bool                                        _incomplete = false;
  //! the client accepts LocationLink as definition ('linkSupport')
  bool                                        _linkSupport = false;
  //! the client shows the details of a completion item ('labelDetailsSupport')
  bool                                        _labelDetails = false;
  //! the last completion, for completionResolve()
  struct {
    int           id = 0;
    std::string   uri;
    //! in the last valid document
    doc::Position position;
    //! the function or module the named arguments belong to
    std::string           callee;
    doc::Reference::Kind  calleeKind = doc::Reference::Kind::function;
  }                                           _completion;
  //! while set, scope() keeps the dependencies already checked (see Hold)
  bool                                        _holding    = false;
  //! the OpenSCAD built-ins, see builtins()
  Dependency                                  _builtins;
  bool                                        _builtinsParsed = false;
  std::set<std::string,std::less<>>           _builtinFunctions;
  std::set<std::string,std::less<>>           _builtinModules;
  //! the modules whose annotation starts with 'Deprecated:'
  std::set<std::string,std::less<>>           _deprecatedModules;
  //! keeps the documents met valid until the end of a request
  struct Hold {
    Server &server;
    bool    previous;
    explicit Hold(Server &s) : server{s}, previous{s._holding} {
      if (!previous)
        server._checked.clear();
      server._holding = true;
    }
    ~Hold() {server._holding = previous;}
  };
  bool       _initialized = false;
  bool       _shutdown    = false;
  bool       _exit        = false;
};

} // namespace lsp
