/*
 * OrthoDocs language server implementation
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "server.h"

#include <commons/config.h>

#include <spdlog/spdlog.h>

#include <exception>

using namespace std;

namespace lsp {

int Server::run() {
  while (!_exit) {
    optional<json> message;
    try {
      message = _transport.read();
    } catch(const json::parse_error &e) {
      error(nullptr,ParseError,e.what());
      continue;
    }
    if (!message)
      break;  // end of input without 'exit'
    dispatch(*message);
  }
  return _shutdown ? 0 : 1;
}

void Server::dispatch(const json &message) {
  if (!message.is_object() || !message.contains("method")) {
    // responses to server requests are not used: ignore them
    if (!message.contains("id") || message.contains("result") || message.contains("error"))
      return;
    error(message["id"],InvalidRequest,"Missing method");
    return;
  }
  const auto  method  = message["method"].get<string>();
  const auto  request = message.contains("id");
  const auto  id      = request ? message["id"] : json();
  const auto  params  = message.value("params",json::object());
  spdlog::debug("{} '{}'",request ? "request" : "notification",method);

  try {
    if (method=="exit") {
      _exit = true;
    } else if (method=="initialize") {
      if (_initialized)
        error(id,InvalidRequest,"Server already initialized");
      else {
        _initialized = true;
        reply(id,initialize(params));
      }
    } else if (!_initialized) {
      if (request)
        error(id,ServerNotInitialized,"Server not initialized");
    } else if (_shutdown) {
      if (request)
        error(id,InvalidRequest,"Server shutting down");
    } else if (method=="shutdown") {
      _shutdown = true;
      reply(id,nullptr);
    } else if (method=="initialized") {
      // nothing to do
    } else if (request) {
      error(id,MethodNotFound,"Method not found: "+method);
    }
    // unknown notifications (including '$/...' ones) are ignored
  } catch(const exception &e) {
    spdlog::error("{}: {}",method,e.what());
    if (request)
      error(id,InternalError,e.what());
  }
}

void Server::reply(const json &id, const json &result) {
  _transport.write({{"jsonrpc","2.0"},{"id",id},{"result",result}});
}

void Server::error(const json &id, int code, const string &message) {
  _transport.write({{"jsonrpc","2.0"},{"id",id},{"error",{{"code",code},{"message",message}}}});
}

json Server::initialize(const json &) {
  return {
    {"capabilities",json::object()},
    {"serverInfo",{{"name","orthodocs-lsp"},{"version",ODOX_VERSION_STR}}}
  };
}

} // namespace lsp
