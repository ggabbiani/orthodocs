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
#include <string>

namespace lsp {

/**
 * Dispatches LSP messages: lifecycle (initialize, initialized, shutdown and
 * exit), text document synchronization (full) publishing the syntax errors
 * of every open document, and document outline (textDocument/documentSymbol).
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
  bool       _initialized = false;
  bool       _shutdown    = false;
  bool       _exit        = false;
};

} // namespace lsp
