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

#include <string>

namespace lsp {

/**
 * Dispatches LSP messages. Only the lifecycle is managed for now:
 * initialize, initialized, shutdown and exit.
 */
class Server {
public:
  explicit Server(Transport &transport) : _transport{transport} {}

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

  Transport &_transport;
  bool       _initialized = false;
  bool       _shutdown    = false;
  bool       _exit        = false;
};

} // namespace lsp
