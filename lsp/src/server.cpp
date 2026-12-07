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
#include "convert.h"

#include <commons/config.h>
#include <commons/globals.h>
#include <commons/utils.h>

#include <spdlog/spdlog.h>

#include <algorithm>
#include <exception>
#include <tuple>
#include <vector>

using namespace std;

namespace fs=std::filesystem;

namespace {

// LSP constants
enum TextDocumentSyncKind {Full=1};
enum DiagnosticSeverity {Error=1};
enum SymbolKind {Module=2, Function=12, Variable=13};

/*
 * the innermost message of a (possibly nested) exception, without the
 * 'file:line - ' prefix added by error::info()
 */
string message(const exception &e) {
  try {
    rethrow_if_nested(e);
  } catch(const exception &nested) {
    return message(nested);
  }
  string result = e.what();
  if (auto pos = result.find(" - "); pos!=string::npos)
    result.erase(0,pos+3);
  return result;
}

lsp::json position(string_view text, size_t line, size_t column) {
  return {{"line",line},{"character",lsp::utf16Column(lsp::line(text,line),column)}};
}

// model range (1-based lines, code point columns) to LSP range
lsp::json range(string_view text, const doc::Range &r) {
  return {
    {"start",position(text,r.start.line ? r.start.line-1 : 0,r.start.column)},
    {"end",  position(text,r.end.line   ? r.end.line-1   : 0,r.end.column)}
  };
}

// only the first line of multi-line values
string firstLine(const string &value) {
  auto nl = value.find_first_of("\r\n");
  return nl==string::npos ? value : value.substr(0,nl)+"…";
}

lsp::json symbol(string_view text, const string &name, int kind, const string &detail, const doc::Range &whole, const doc::Range &selection) {
  lsp::json result = {
    {"name",name},
    {"kind",kind},
    {"range",range(text,whole)},
    {"selectionRange",range(text,selection)}
  };
  if (!detail.empty())
    result["detail"] = detail;
  return result;
}

} // namespace

namespace lsp {

Server::Server(Transport &transport) : _transport{transport}, _language{language::Extension::factory("scad")} {
  if (!_language)
    throw runtime_error("SCAD language extension not available");
}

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
    } else if (method=="textDocument/didOpen") {
      didOpen(params);
    } else if (method=="textDocument/didChange") {
      didChange(params);
    } else if (method=="textDocument/didClose") {
      didClose(params);
    } else if (method=="textDocument/documentSymbol") {
      reply(id,documentSymbol(params));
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
    {"capabilities",{
      {"textDocumentSync",{{"openClose",true},{"change",Full}}},
      {"documentSymbolProvider",true}
    }},
    {"serverInfo",{{"name","orthodocs-lsp"},{"version",ODOX_VERSION_STR}}}
  };
}

void Server::didOpen(const json &params) {
  const auto &doc = params.at("textDocument");
  const auto  uri = doc.at("uri").get<string>();
  _documents[uri] = {doc.at("text").get<string>(),doc.value("version",json())};
  analyze(uri);
}

void Server::didChange(const json &params) {
  const auto uri  = params.at("textDocument").at("uri").get<string>();
  auto       i    = _documents.find(uri);
  if (i==_documents.end()) {
    spdlog::warn("didChange on not open document {}",uri);
    return;
  }
  // full synchronization: the last change carries the whole text
  const auto &changes = params.at("contentChanges");
  if (!changes.empty())
    i->second.text  = changes.back().at("text").get<string>();
  i->second.version = params["textDocument"].value("version",json());
  analyze(uri);
}

void Server::didClose(const json &params) {
  const auto uri = params.at("textDocument").at("uri").get<string>();
  _documents.erase(uri);
  // clear the client diagnostics
  publish(uri,json::array());
}

void Server::analyze(const string &uri) {
  auto                              &doc = _documents.at(uri);
  language::Extension::Diagnostics  diagnostics;
  auto                              result = json::array();
  try {
    doc::Graph graph;  // dependencies are not used yet
    // on syntax errors the last valid document is kept (outline)
    if (auto document = _language->parse(source(uri),doc.text,0,graph,diagnostics))
      doc.document = std::move(document);
  } catch(const exception &e) {
    // semantic errors (i.e. duplicate definitions) have no position yet
    spdlog::debug("{}: {}",uri,e.what());
    result.push_back({
      {"range",{{"start",position(doc.text,0,0)},{"end",position(doc.text,0,0)}}},
      {"severity",Error},
      {"source","orthodocs"},
      {"message",message(e)}
    });
  }
  for (const auto &d: diagnostics) {
    auto line = d.line ? d.line-1 : 0;  // LSP lines are 0-based
    result.push_back({
      {"range",{
        {"start",position(doc.text,line,d.column)},
        {"end",  position(doc.text,line,d.column+d.length)}
      }},
      {"severity",Error},
      {"source","orthodocs"},
      {"message",d.message}
    });
  }
  publish(uri,result,doc.version);
}

json Server::documentSymbol(const json &params) const {
  const auto uri  = params.at("textDocument").at("uri").get<string>();
  auto       i    = _documents.find(uri);
  if (i==_documents.end())
    return nullptr;
  const auto &[text,version,document] = i->second;
  auto result = json::array();
  if (!document)
    return result;

  // the index holds only the public, not nested items: sorted by position
  vector<const doc::Item*> items;
  for (const auto &item: document->index)
    if (item->type!="package")
      items.push_back(item.get());
  sort(items.begin(),items.end(),[](const doc::Item *a, const doc::Item *b) {
    return tie(a->range.start.line,a->range.start.column)<tie(b->range.start.line,b->range.start.column);
  });

  for (const auto *item: items) {
    if (item->type=="variable") {
      result.push_back(symbol(text,item->name,Variable,firstLine(item->defaults),item->range,item->selection));
      continue;
    }
    string signature = "(";
    auto   children  = json::array();
    for (const auto &p: item->parameters) {
      if (signature.size()>1)
        signature += ", ";
      signature += p->name;
      if (!p->defaults.empty())
        signature += '='+firstLine(p->defaults);
      children.push_back(symbol(text,p->name,Variable,firstLine(p->defaults),p->range,p->selection));
    }
    signature += ')';
    auto s = symbol(text,item->name,item->type=="function" ? Function : Module,signature,item->range,item->selection);
    s["children"] = children;
    result.push_back(s);
  }
  return result;
}

void Server::publish(const string &uri, const json &diagnostics, const json &version) {
  json params = {{"uri",uri},{"diagnostics",diagnostics}};
  if (!version.is_null())
    params["version"] = version;
  _transport.write({{"jsonrpc","2.0"},{"method","textDocument/publishDiagnostics"},{"params",params}});
}

fs::path Server::source(const string &uri) {
  auto path = uriToPath(uri);
  if (!path)
    return "untitled.scad";
  auto normal = fs::weakly_canonical(*path);
  if (is_sub_of(normal,cli::srcRoot()))
    return fs::relative(normal,cli::srcRoot());
  return normal;
}

} // namespace lsp
