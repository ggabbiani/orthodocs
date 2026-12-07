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

#include "transport.h"

#include <commons/extensions.h>

#include <filesystem>
#include <map>
#include <set>
#include <vector>
#include <string>

namespace lsp {

/**
 * Dispatches LSP messages: lifecycle (initialize, initialized, shutdown and
 * exit), text document synchronization (full) publishing the syntax errors
 * of every open document, document outline (textDocument/documentSymbol) and
 * documentation on hover (textDocument/hover).
 */
class Server {
public:
  explicit Server(Transport &transport);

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

  /**
   * the last valid document of the «source root» relative «source» package:
   * from the editor when open (unsaved text), from the disk otherwise,
   * parsed again only when modified; nullptr when not available
   */
  const Document *dependency(const std::filesystem::path &source);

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
  };

  Transport                           &_transport;
  const language::Extension           *_language;
  std::map<std::string,TextDocument>  _documents;

  //! packages not open in the editor, parsed from the disk
  struct Dependency {
    std::filesystem::file_time_type time;
    Document::Owner                 document;
  };
  std::map<std::filesystem::path,Dependency> _dependencies;
  //! dependencies whose modification time was checked by the current scope()
  std::set<std::filesystem::path>             _checked;
  bool       _initialized = false;
  bool       _shutdown    = false;
  bool       _exit        = false;
};

} // namespace lsp
