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
#include "builtins.h"
#include "convert.h"

#include <commons/config.h>
#include <commons/globals.h>
#include <commons/utils.h>
#include <scad/document.h>

#include <spdlog/spdlog.h>

#include <algorithm>
#include <exception>
#include <functional>
#include <set>
#include <fstream>
#include <iterator>
#include <tuple>
#include <vector>

using namespace std;

namespace fs=std::filesystem;

namespace {

// LSP constants
enum TextDocumentSyncKind {Full=1};
enum DiagnosticSeverity {Error=1, Warning=2, Information=3};

// semantic tokens legend: the order is the index sent to the client
enum TokenType {TokenFunction, TokenModule, TokenParameter, TokenVariable};
enum TokenModifier {ModDeclaration=1, ModDefaultLibrary=2, ModDeprecated=4};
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

// the lines of a text, split once by lsp::lines()
using Lines = vector<string_view>;

lsp::json position(const Lines &lines, size_t line, size_t column) {
  return {{"line",line},{"character",lsp::utf16Column(line<lines.size() ? lines[line] : string_view(),column)}};
}

// model range (1-based lines, code point columns) to LSP range
lsp::json range(const Lines &lines, const doc::Range &r) {
  return {
    {"start",position(lines,r.start.line ? r.start.line-1 : 0,r.start.column)},
    {"end",  position(lines,r.end.line   ? r.end.line-1   : 0,r.end.column)}
  };
}

// only the first line of multi-line values
string firstLine(const string &value) {
  auto nl = value.find_first_of("\r\n");
  return nl==string::npos ? value : value.substr(0,nl)+"…";
}

lsp::json symbol(const Lines &lines, const string &name, int kind, const string &detail, const doc::Range &whole, const doc::Range &selection) {
  lsp::json result = {
    {"name",name},
    {"kind",kind},
    {"range",range(lines,whole)},
    {"selectionRange",range(lines,selection)}
  };
  if (!detail.empty())
    result["detail"] = detail;
  return result;
}

bool callable(const doc::Item *item) {
  return dynamic_cast<const scad::doc::Function*>(item) || dynamic_cast<const scad::doc::Module*>(item);
}

const scad::doc::Package *package(const Document *document) {
  for (const auto &item: document->index)
    if (auto pkg = dynamic_cast<const scad::doc::Package*>(item.get()))
      return pkg;
  return nullptr;
}

string code(const doc::Item *item) {
  if (auto f = dynamic_cast<const scad::doc::Function*>(item))
    return "function "+f->signature();
  if (auto m = dynamic_cast<const scad::doc::Module*>(item))
    return "module "+m->signature();
  return item->defaults.empty() ? item->name : item->name+" = "+item->defaults;
}

// trailing new lines removed
string trimmed(const string &s) {
  auto end = s.find_last_not_of("\r\n");
  return end==string::npos ? string() : s.substr(0,end+1);
}

// annotation text: cross-references and relative images linked
string prose(const doc::Annotation &annotation, const lsp::XrefResolver &xrefs, const lsp::ImageResolver &images) {
  auto result = lsp::linkXrefs(trimmed(annotation.data()),xrefs);
  return images ? lsp::linkImages(result,images) : result;
}

// hover contents: same information as the generated documentation
string markdown(const doc::Item *item, const Document *document, const lsp::XrefResolver &xrefs, const lsp::ImageResolver &images) {
  string result = "```scad\n"+code(item)+"\n```\n";
  if (!item->annotation.empty())
    result += "\n"+prose(item->annotation,xrefs,images)+"\n";
  bool header = false;
  for (const auto &p: item->parameters) {
    if (p->annotation.empty())
      continue;
    if (!header) {
      result += "\n__Parameters:__\n";
      header = true;
    }
    result += "\n__"+p->name+"__";
    if (!p->defaults.empty())
      result += " = `"+p->defaults+"`";
    result += "  \n"+prose(p->annotation,xrefs,images)+"\n";
  }
  return result+"\n---\n\n*"+document->source.generic_string()+"*";
}

string markdown(const doc::Parameter *param, const doc::Item *owner, const lsp::XrefResolver &xrefs, const lsp::ImageResolver &images) {
  string result = "```scad\n"+(param->defaults.empty() ? param->name : param->name+" = "+param->defaults)+"\n```\n";
  if (!param->annotation.empty())
    result += "\n"+prose(param->annotation,xrefs,images)+"\n";
  return result+"\n---\n\n*parameter of "+owner->type+" "+owner->name+"*";
}

// a value given to a special variable with no definition
string markdown(const doc::Reference *given, const Document *document) {
  using Kind = doc::Reference::Kind;
  string result = "```scad\n"+given->name+" = "+given->value+"\n```\n\n---\n\n*";
  if (given->kind==Kind::argument)
    result += string("passed to ")+(given->calleeKind==Kind::function ? "function" : "module")+" `"+given->callee+"`, ";
  return result+document->source.generic_string()+"*";
}

bool contains(const doc::Range &range, const doc::Position &p) {
  return tie(range.start.line,range.start.column)<=tie(p.line,p.column) && tie(p.line,p.column)<tie(range.end.line,range.end.column);
}

} // namespace

namespace lsp {

Server::Server(Transport &transport, vector<fs::path> libraries, const optional<fs::path> &builtins) : _transport{transport}, _language{language::Extension::factory("scad")}, _libraries{std::move(libraries)} {
  if (!_language)
    throw runtime_error("SCAD language extension not available");
  if (builtins) {
    ifstream is(*builtins);  // text mode, as the dependencies
    if (!is)
      throw runtime_error("can't read the built-ins file '"+builtins->string()+"'");
    _builtins.text.assign(istreambuf_iterator<char>(is),istreambuf_iterator<char>());
  } else
    _builtins.text = builtinsScad;
}

const Document *Server::builtins() {
  using Kind = doc::Reference::Kind;
  if (_builtinsParsed)
    return _builtins.document.get();
  _builtinsParsed = true;
  try {
    doc::Graph                        graph;
    language::Extension::Diagnostics  diagnostics;
    _builtins.document = _language->parse("builtins.scad",_builtins.text,0,graph,diagnostics);
  } catch(const exception &e) {
    spdlog::error("OpenSCAD built-ins: {}",e.what());
  }
  const auto *document = _builtins.document.get();
  if (!document) {
    spdlog::error("OpenSCAD built-ins not available: unknown names are not reported");
    return nullptr;
  }
  for (const auto &r: document->references) {
    if (!r.definition || r.local)
      continue;
    if (r.kind==Kind::function)
      _builtinFunctions.insert(r.name);
    else if (r.kind==Kind::module) {
      _builtinModules.insert(r.name);
      auto t = target(document,&r);
      if (t.item && trimmed(t.item->annotation.data()).rfind("Deprecated:",0)==0)
        _deprecatedModules.insert(r.name);
    }
  }
  return document;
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
    } else if (method=="textDocument/hover") {
      reply(id,hover(params));
    } else if (method=="textDocument/definition") {
      reply(id,definition(params));
    } else if (method=="textDocument/semanticTokens/full") {
      reply(id,semanticTokens(params));
    } else if (method=="textDocument/completion") {
      reply(id,completion(params));
    } else if (method=="completionItem/resolve") {
      reply(id,completionResolve(params));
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

json Server::initialize(const json &params) {
  // 'capabilities' members are all optional
  if (const json::json_pointer link("/capabilities/textDocument/definition/linkSupport"); params.contains(link))
    _linkSupport = params.at(link)==true;
  if (const json::json_pointer details("/capabilities/textDocument/completion/completionItem/labelDetailsSupport"); params.contains(details))
    _labelDetails = params.at(details)==true;
  // without --src-root: the workspace folder, then the current directory
  if (cli::srcRoot().empty()) {
    optional<fs::path> folder;
    auto uri = [&params](const char *key) -> string {
      auto i = params.find(key);
      return i!=params.end() && i->is_string() ? i->get<string>() : string();
    };
    if (auto root = uri("rootUri"); !root.empty())
      folder = uriToPath(root);
    else if (auto folders = params.find("workspaceFolders"); folders!=params.end() && folders->is_array() && !folders->empty() && folders->front().contains("uri"))
      folder = uriToPath(folders->front().at("uri").get<string>());
    else if (auto path = uri("rootPath"); !path.empty())
      folder = fs::path(path);
    error_code error;
    auto root = folder ? fs::canonical(*folder,error) : fs::path();
    cli::srcRoot.value = !folder || error || !fs::is_directory(root,error) ? fs::current_path() : root;
    spdlog::info("source root: {}",cli::srcRoot().string());
  }
  return {
    {"capabilities",{
      {"textDocumentSync",{{"openClose",true},{"change",Full}}},
      {"documentSymbolProvider",true},
      {"hoverProvider",true},
      {"definitionProvider",true},
      {"completionProvider",{{"resolveProvider",true},{"triggerCharacters",{"$","<","/"}}}},
      {"semanticTokensProvider",{
        {"legend",{
          {"tokenTypes",{"function","module","parameter","variable"}},
          {"tokenModifiers",{"declaration","defaultLibrary","deprecated"}}
        }},
        {"full",true}
      }}
    }},
    {"serverInfo",{{"name","orthodocs-lsp"},{"version",cli::buildVersion()}}}
  };
}

void Server::didOpen(const json &params) {
  const auto &doc = params.at("textDocument");
  const auto  uri = doc.at("uri").get<string>();
  // the source path costs filesystem calls: computed once
  _documents[uri] = {doc.at("text").get<string>(),doc.value("version",json()),nullptr,{},source(uri)};
  analyze(uri);
  // dependencies parsed in advance (diagnostics already published): the first
  // hover won't wait for them
  scope(_documents[uri].document.get(),true);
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
  bool valid = false;  // the current text was parsed without errors
  const auto                        lines = lsp::lines(doc.text);
  try {
    doc::Graph graph;  // dependencies are not used yet
    // on syntax errors the last valid document is kept (outline)
    if (auto document = _language->parse(doc.source,doc.text,0,graph,diagnostics)) {
      doc.document  = std::move(document);
      doc.validText = doc.text;
      valid         = true;
    }
  } catch(const exception &e) {
    // semantic errors (i.e. duplicate definitions) have no position yet
    spdlog::debug("{}: {}",uri,e.what());
    result.push_back({
      {"range",{{"start",position(lines,0,0)},{"end",position(lines,0,0)}}},
      {"severity",Error},
      {"source","orthodocs"},
      {"message",message(e)}
    });
  }
  for (const auto &d: diagnostics) {
    auto line = d.line ? d.line-1 : 0;  // LSP lines are 0-based
    result.push_back({
      {"range",{
        {"start",position(lines,line,d.column)},
        {"end",  position(lines,line,d.column+d.length)}
      }},
      {"severity",Error},
      {"source","orthodocs"},
      {"message",d.message}
    });
  }
  doc.valid = valid;
  // semantic checks need positions matching the text
  if (valid)
    for (auto &d: semantic(doc.document.get(),lines))
      result.push_back(std::move(d));
  publish(uri,result,doc.version);
}

json Server::semantic(const Document *document, const vector<string_view> &lines) {
  using Kind = doc::Reference::Kind;
  auto result = json::array();
  auto diagnostic = [&lines,&result](const doc::Range &r, int severity, const string &message) {
    result.push_back({
      {"range",range(lines,r)},
      {"severity",severity},
      {"source","orthodocs"},
      {"message",message}
    });
  };

  // include/use not found anywhere: names could be defined there
  if (auto pkg = package(document))
    for (const auto &u: pkg->unresolved)
      if (!library(u))
        diagnostic(u.range,Information,"'"+u.path+"' not found (package directory, library paths): names defined there are not checked");

  // definitions repeated in the same scope: OpenSCAD keeps the last one
  {
    map<tuple<int,string,bool,size_t,size_t>,const doc::Reference*> seen;
    for (const auto &r: document->references) {
      if (!r.definition)
        continue;
      auto key = make_tuple(static_cast<int>(r.kind),r.name,r.local,r.scope.start.line,r.scope.start.column);
      if (auto [i,inserted] = seen.try_emplace(key,&r); !inserted) {
        const char *what = r.kind==Kind::function ? "function" : r.kind==Kind::module ? "module" : "variable";
        diagnostic(r.range,Warning,string(what)+" '"+r.name+"' already defined at line "+to_string(i->second->range.start.line));
      }
    }
  }

  const auto [functions,modules,variables,incomplete] = names(document);
  if (incomplete)
    return result;  // a dependency is missing, unresolved or has syntax errors

  auto visible = [document](const doc::Reference &use, Kind kind) {
    for (const auto &r: document->references)
      if (r.definition && r.local && r.kind==kind && r.name==use.name && contains(r.scope,use.range.start))
        return true;
    return false;
  };
  for (const auto &r: document->references) {
    if (r.definition)
      continue;
    if (r.kind==Kind::module && !modules.count(r.name) && !_builtinModules.count(r.name) && !visible(r,Kind::module))
      diagnostic(r.range,Warning,"unknown module '"+r.name+"'");
    else if (r.kind==Kind::function && !functions.count(r.name) && !_builtinFunctions.count(r.name)
         && !variables.count(r.name) && !visible(r,Kind::function))
      diagnostic(r.range,Warning,"unknown function '"+r.name+"'");
  }
  return result;
}

Server::Names Server::names(const Document *document) {
  using Kind = doc::Reference::Kind;
  Names result;
  // global functions and modules visible: document, includes, used packages
  const auto *builtin = builtins();
  for (const auto *d: scope(document,true))
    for (const auto &r: d->references)
      if (d!=builtin && r.definition && !r.local) {
        if (r.kind==Kind::function)
          result.functions.insert(r.name);
        else if (r.kind==Kind::module)
          result.modules.insert(r.name);
      }
  result.incomplete = _incomplete;
  // variables possibly holding a function literal: global ones of the include
  // closure, any one of this document (let, for, parameters...)
  for (const auto *d: scope(document,false))
    for (const auto &r: d->references)
      if (d!=builtin && r.kind==Kind::variable && (d==document || (r.definition && !r.local)))
        result.variables.insert(r.name);
  return result;
}

json Server::semanticTokens(const json &params) {
  using Kind = doc::Reference::Kind;
  const auto  uri     = params.at("textDocument").at("uri").get<string>();
  json        result  = {{"data",json::array()}};
  auto        i       = _documents.find(uri);
  if (i==_documents.end() || !i->second.document)
    return result;
  const auto  &text     = i->second.text;
  const auto  *document = i->second.document.get();
  const auto  visible   = names(document);

  using Start = pair<size_t,size_t>;
  auto start = [](const doc::Range &r) {return Start{r.start.line,r.start.column};};
  // parameters are visible in the whole function or module definition
  set<Start>                                        bodies;
  // local definitions by name
  map<string,vector<const doc::Reference*>,less<>>  locals;
  for (const auto &r: document->references)
    if (r.definition) {
      if (r.kind!=Kind::variable)
        bodies.insert(start(r.body));
      if (r.local)
        locals[r.name].push_back(&r);
    }
  auto parameter = [&](const doc::Reference &d) {
    return d.kind==Kind::variable && d.local && bodies.count(start(d.scope));
  };
  // the innermost local definition visible at «use»
  auto local = [&](const doc::Reference &use, Kind kind) {
    const doc::Reference *found = nullptr;
    auto named = locals.find(use.name);
    if (named==locals.end())
      return found;
    for (const auto *d: named->second)
      if (d->kind==kind && contains(d->scope,use.range.start)
      && (!found || start(d->scope)>start(found->scope)))
        found = d;
    return found;
  };

  // the lines of the text, split once
  const auto lines = lsp::lines(text);
  vector<lsp::SemanticToken> tokens;
  for (const auto &r: document->references) {
    // [type,modifiers] of the name, none when unknown
    optional<pair<unsigned,unsigned>> token;
    if (r.kind==Kind::argument)
      token = {TokenParameter,0};
    else if (r.definition)
      token = {r.kind==Kind::function ? TokenFunction : r.kind==Kind::module ? TokenModule : parameter(r) ? TokenParameter : TokenVariable,ModDeclaration};
    else if (r.kind==Kind::module) {
      // user definitions take the place of the built-ins
      if (local(r,Kind::module) || visible.modules.count(r.name))
        token = {TokenModule,0};
      else if (_builtinModules.count(r.name))
        token = {TokenModule,ModDefaultLibrary|(_deprecatedModules.count(r.name) ? ModDeprecated : 0)};
    } else if (r.kind==Kind::function) {
      if (local(r,Kind::function) || visible.functions.count(r.name))
        token = {TokenFunction,0};
      else if (_builtinFunctions.count(r.name))
        token = {TokenFunction,ModDefaultLibrary};
      else if (visible.variables.count(r.name))
        token = {TokenVariable,0};  // a variable holding a function literal
    } else {
      auto d = local(r,Kind::variable);
      token = {d && parameter(*d) ? TokenParameter : TokenVariable,0};
    }
    if (!token)
      continue;
    const auto  line  = r.range.start.line-1;
    if (line>=lines.size())
      continue;
    const auto  txt   = lines[line];
    const auto  col   = lsp::utf16Column(txt,r.range.start.column);
    // the last valid document while the text has syntax errors: only the
    // names still found at their place
    if (!i->second.valid) {
      auto id = lsp::identifierAt(txt,lsp::byteOffset(txt,col));
      if (!id || lsp::utf16Offset(txt,id->begin)!=col || txt.substr(id->begin,id->end-id->begin)!=r.name)
        continue;
    }
    tokens.push_back({line,col,lsp::utf16Offset(r.name,r.name.size()),token->first,token->second});
  }
  result["data"] = lsp::encode(std::move(tokens));
  return result;
}

json Server::documentSymbol(const json &params) const {
  using Kind = doc::Reference::Kind;
  const auto uri  = params.at("textDocument").at("uri").get<string>();
  auto       i    = _documents.find(uri);
  if (i==_documents.end())
    return nullptr;
  const auto lines     = lsp::lines(i->second.text);
  const auto &document = i->second.document;
  auto result = json::array();
  if (!document)
    return result;

  // every definition, private and nested ones included, in source order
  vector<const doc::Reference*> defs;
  for (const auto &r: document->references)
    if (r.definition)
      defs.push_back(&r);
  auto starts = [](const doc::Range &a, const doc::Range &b) {
    return a.start.line==b.start.line && a.start.column==b.start.column;
  };
  auto callable = [](const doc::Reference *r) {return r->kind==Kind::function || r->kind==Kind::module;};
  // parameters of a function or module: local definitions whose scope is it
  auto parameter = [&](const doc::Reference *r, const doc::Reference *owner) {
    return r->local && starts(r->scope,owner->body);
  };
  // parent: the function or module defining the parameter, or the innermost
  // one containing the (block) scope of a nested definition
  vector<int> parent(defs.size(),-1);
  for (size_t d=0; d<defs.size(); ++d) {
    if (!defs[d]->local)
      continue;
    for (size_t o=0; o<defs.size(); ++o)
      if (o!=d && callable(defs[o]) && (parameter(defs[d],defs[o]) || contains(defs[o]->body,defs[d]->scope.start))) {
        if (parent[d]<0 || tie(defs[o]->body.start.line,defs[o]->body.start.column)>tie(defs[parent[d]]->body.start.line,defs[parent[d]]->body.start.column))
          parent[d] = o;
      }
  }
  // signatures from the parameter definitions
  auto signature = [&](size_t o) {
    string result = "(";
    for (size_t d=0; d<defs.size(); ++d)
      if (parent[d]==(int)o && parameter(defs[d],defs[o])) {
        if (result.size()>1)
          result += ", ";
        result += defs[d]->name;
        if (!defs[d]->value.empty())
          result += '='+firstLine(defs[d]->value);
      }
    return result+')';
  };
  function<json(int)> children = [&](int o) {
    auto nodes = json::array();
    for (size_t d=0; d<defs.size(); ++d) {
      if (parent[d]!=o)
        continue;
      const auto *r = defs[d];
      auto kind = r->kind==Kind::function ? Function : r->kind==Kind::module ? Module : Variable;
      auto node = symbol(lines,r->name,kind,callable(r) ? signature(d) : firstLine(r->value),r->body,r->range);
      if (callable(r))
        node["children"] = children(d);
      nodes.push_back(node);
    }
    return nodes;
  };
  return children(-1);
}

const Document *Server::dependency(const fs::path &source) {
  // open documents first: their text may be unsaved
  for (const auto &[uri,doc]: _documents)
    if (doc.source==source)
      return doc.document.get();

  // checked once per scope(): documents already collected stay valid
  if (auto i=_dependencies.find(source); i!=_dependencies.end() && _checked.count(source))
    return i->second.document.get();
  _checked.insert(source);

  error_code  error;
  auto        time = fs::last_write_time(cli::srcRoot()/source,error);
  if (error)
    return nullptr;
  auto [i,inserted] = _dependencies.try_emplace(source);
  auto &dep = i->second;
  if (inserted || dep.time!=time) {
    spdlog::debug("parsing dependency {}",source.string());
    dep.time = time;
    dep.document.reset();
    try {
      // read here: the text is needed for the UTF-16 positions
      ifstream is(cli::srcRoot()/source);  // text mode, as the command line
      dep.text.assign(istreambuf_iterator<char>(is),istreambuf_iterator<char>());
      doc::Graph                        graph;
      language::Extension::Diagnostics  diagnostics;
      dep.document = _language->parse(source,dep.text,0,graph,diagnostics);
    } catch(const exception &e) {
      spdlog::debug("{}: {}",source.string(),e.what());
    }
  }
  return dep.document.get();
}

void Server::includes(const Document *document, vector<const Document*> &closure) {
  if (!document) {
    _incomplete = true;  // missing or with syntax errors
    return;
  }
  if (find(closure.begin(),closure.end(),document)!=closure.end())
    return;
  closure.push_back(document);
  if (auto pkg = package(document)) {
    for (const auto &included: pkg->includes)
      includes(dependency(fs::path(included+_language->sourcePostfix())),closure);
    // outside the source root or in the library directories
    for (const auto &u: pkg->unresolved) {
      auto source = library(u);
      if (!source)
        _incomplete = true;
      else if (u.kind==scad::doc::Package::Unresolved::Kind::include)
        includes(dependency(*source),closure);
    }
  }
}

optional<fs::path> Server::library(const scad::doc::Package::Unresolved &u) {
  // relative to the source root when inside it, absolute otherwise
  auto source = [](const fs::path &file) {
    return is_sub_of(file,cli::srcRoot()) ? fs::relative(file,cli::srcRoot()) : file;
  };
  if (u.reason==scad::doc::Package::Unresolved::Reason::outside)
    return source(u.file);
  if (auto i=_found.find(u.path); i!=_found.end())
    return i->second;
  optional<fs::path> result;
  if (auto file = searchLibraries(u.path))
    result = source(*file);
  _found.emplace(u.path,result);
  return result;
}

optional<fs::path> Server::searchLibraries(const string &path) const {
  for (const auto &directory: _libraries) {
    error_code error;
    auto file = fs::canonical(directory/path,error);
    if (!error && fs::is_regular_file(file,error))
      return file;
  }
  return nullopt;
}

vector<const Document*> Server::scope(const Document *document, bool callables) {
  // during a request the documents already met must stay valid
  if (!_holding) {
    _checked.clear();
    _found.clear();  // libraries added or removed meanwhile
  }
  _incomplete = false;
  vector<const Document*> closure;
  includes(document,closure);
  // the OpenSCAD built-ins, after every other definition
  auto builtin = [this,&closure]() {
    if (const auto *b = builtins())
      closure.push_back(b);
    else
      _incomplete = true;
    return closure;
  };
  if (!callables)
    return builtin();
  // used packages (with their includes) after the include closure
  const auto  included  = closure.size();
  for (size_t i=0; i<included; ++i)
    if (auto pkg = package(closure[i]))
    {
      for (const auto &used: pkg->uses)
        includes(dependency(fs::path(used+_language->sourcePostfix())),closure);
      for (const auto &u: pkg->unresolved)
        if (u.kind==scad::doc::Package::Unresolved::Kind::use)
          if (auto source = library(u))
            includes(dependency(*source),closure);
    }
  return builtin();
}

XrefResolver Server::xrefs(const Document *document) {
  return [this,document](XrefKind kind, const string &name) -> optional<string> {
    using Kind = doc::Reference::Kind;
    auto k = kind==XrefKind::function ? Kind::function : kind==XrefKind::module ? Kind::module : Kind::variable;
    // global definitions only: no local scope contains line 0
    auto found = lookup(document,name,{k},doc::Position{0,0});
    // the built-ins have no file to open
    if (found.empty() || found.front().document==builtins())
      return nullopt;
    const auto &start = found.front().definition->range.start;
    // VS Code opens 'file:' links at the line (and column) of the fragment
    return uri(found.front().document)+"#L"+to_string(start.line)+","+to_string(start.column+1);
  };
}

ImageResolver Server::images(const Document *document) const {
  // the page generated by orthodocs: same path under the document root
  if (cli::docRoot().empty() || document->source.is_absolute())
    return {};
  auto page = cli::docRoot()/document->source.parent_path();
  return [page](const fs::path &relative) -> optional<string> {
    error_code error;
    auto file = fs::canonical(page/relative,error);
    if (error || !fs::is_regular_file(file,error))
      return nullopt;
    return pathToUri(file);
  };
}

Server::Target Server::target(const Document *document, const doc::Reference *definition) {
  Target t{document,definition};
  auto match = [&](const doc::Item::Owner &item) {
    // the item defined here
    if (item->name==definition->name && item->selection.start.line==definition->range.start.line && item->selection.start.column==definition->range.start.column)
      t.item = item.get();
    // a parameter of a function or module
    else if (definition->local && callable(item.get()) && item->range.start.line==definition->scope.start.line && item->range.start.column==definition->scope.start.column)
      for (const auto &p: item->parameters)
        if (p->name==definition->name) {
          t.param = p.get();
          t.owner = item.get();
        }
  };
  // documented items first, then the private and nested ones
  for (const auto &item: document->index)
    match(item);
  for (const auto &item: document->undocumented)
    match(item);
  return t;
}

vector<Server::Target> Server::lookup(const Document *current, const string &name, const vector<doc::Reference::Kind> &kinds, const doc::Position &cursor) {
  using Kind = doc::Reference::Kind;
  for (auto kind: kinds) {
    // local definitions visible at the cursor: the innermost scope wins
    const doc::Reference *local = nullptr;
    for (const auto &r: current->references)
      if (r.definition && r.local && r.kind==kind && r.name==name && contains(r.scope,cursor))
        if (!local || tie(r.scope.start.line,r.scope.start.column)>tie(local->scope.start.line,local->scope.start.column))
          local = &r;
    if (local)
      return {target(current,local)};
    // global definitions: the first document defining the name
    for (const auto *document: scope(current,kind!=Kind::variable)) {
      vector<Target> found;
      for (const auto &r: document->references)
        if (r.definition && !r.local && r.kind==kind && r.name==name)
          found.push_back(target(document,&r));
      if (!found.empty())
        return found;
    }
  }
  return {};
}

vector<Server::Target> Server::dynamic(const Document *current, const string &name) {
  using Kind = doc::Reference::Kind;
  if (name.empty() || name.front()!='$')
    return {};
  vector<Target> definitions, given;
  for (const auto *document: scope(current,true))
    for (const auto &r: document->references) {
      if (r.name!=name)
        continue;
      if (r.definition && r.kind==Kind::variable)
        definitions.push_back(target(document,&r));
      // 'echo' and 'assert' have no callee: they pass nothing on
      else if (!r.definition && !r.value.empty() && (r.kind==Kind::variable || !r.callee.empty()))
        given.push_back({document,&r});
    }
  return definitions.empty() ? given : definitions;
}

vector<const doc::Reference*> Server::parameters(const Target &callee) {
  vector<const doc::Reference*> result;
  const auto &body = callee.definition->body.start;
  for (const auto &r: callee.document->references)
    if (r.definition && r.local && r.scope.start.line==body.line && r.scope.start.column==body.column)
      result.push_back(&r);
  return result;
}

optional<Server::Resolution> Server::resolve(const json &params) {
  const auto uri  = params.at("textDocument").at("uri").get<string>();
  auto       i    = _documents.find(uri);
  if (i==_documents.end() || !i->second.document)
    return nullopt;
  const auto line   = params.at("position").at("line").get<size_t>();
  const auto text   = lsp::line(i->second.text,line);
  const auto id     = identifierAt(text,byteOffset(text,params.at("position").at("character").get<size_t>()));
  if (!id)
    return nullopt;
  const auto name   = string(text.substr(id->begin,id->end-id->begin));
  Resolution result{{
    {"start",{{"line",line},{"character",utf16Offset(text,id->begin)}}},
    {"end",  {{"line",line},{"character",utf16Offset(text,id->end)}}}
  },{}};
  const Document      *current  = i->second.document.get();
  const doc::Position cursor{line+1,codePointOffset(text,id->begin)};
  using Kind = doc::Reference::Kind;

  // what the name is, according to the grammar; the document may be outdated
  // while the text has syntax errors: the name must match
  const doc::Reference *ref = nullptr;
  for (const auto &r: current->references)
    if (r.name==name && contains(r.range,cursor)) {
      ref = &r;
      break;
    }

  result.ref = ref;
  if (ref && ref->kind==Kind::argument) {
    // named argument: the parameter of the called function or module
    for (const auto &callee: lookup(current,ref->callee,{ref->calleeKind},cursor))
      for (const auto *r: parameters(callee))
        if (r->name==name)
          result.targets.push_back(target(callee.document,r));
    // a special variable can be passed to any function or module, even when
    // it is not one of its parameters
    if (result.targets.empty() && name.front()=='$') {
      result.targets = lookup(current,name,{Kind::variable},cursor);
      if (result.targets.empty())
        result.targets = dynamic(current,name);
    }
    return result;
  }

  vector<Kind> kinds;
  if (ref)
    kinds = ref->kind==Kind::function
          ? vector<Kind>{Kind::function,Kind::variable}  // a variable holding a function literal
          : vector<Kind>{ref->kind};
  else {
    // no grammar information: followed by '(' means function or module
    auto next = text.find_first_not_of(" \t",id->end);
    kinds = next!=string_view::npos && text[next]=='('
          ? vector<Kind>{Kind::function,Kind::module}
          : vector<Kind>{Kind::variable};
  }
  result.targets = lookup(current,name,kinds,cursor);
  if (result.targets.empty() && kinds.back()==Kind::variable)
    result.targets = dynamic(current,name);
  return result;
}

string Server::describe(const vector<Target> &targets) {
  string value;
  // the same text once, i.e. a special variable set to the same value in more
  // modules of a file
  set<string> shown;
  for (const auto &t: targets) {
    string md;
    if (t.param)
      md = markdown(t.param,t.owner,xrefs(t.document),images(t.document));
    else if (t.item)
      md = markdown(t.item,t.document,xrefs(t.document),images(t.document));
    else if (!t.definition->definition)
      md = markdown(t.definition,t.document);
    if (!md.empty() && shown.insert(md).second)
      value += (value.empty() ? "" : "\n\n---\n\n")+md;
  }
  return value;
}

json Server::hover(const json &params) {
  using Kind = doc::Reference::Kind;
  // the targets found must survive the lookups of the cross-references
  Hold hold(*this);
  auto resolution = resolve(params);
  if (!resolution)
    return nullptr;
  auto value = describe(resolution->targets);
  // a name passed as positional argument: the parameter it is bound to
  if (const auto *ref = resolution->ref; ref && ref->position>=0) {
    const auto  &uri    = params.at("textDocument").at("uri").get_ref<const string&>();
    const auto  *current= _documents.at(uri).document.get();
    for (const auto &callee: lookup(current,ref->callee,{ref->calleeKind},ref->range.start)) {
      // parameters in definition order
      const auto list = parameters(callee);
      if (const auto position = static_cast<size_t>(ref->position); position<list.size()) {
        const auto t = target(callee.document,list[position]);
        string md = "*passed as parameter `"+list[position]->name+"` of "+(ref->calleeKind==Kind::function ? "function" : "module")+" `"+ref->callee+"`*";
        if (t.param && !t.param->annotation.empty())
          md += "\n\n"+prose(t.param->annotation,xrefs(callee.document),images(callee.document));
        value += (value.empty() ? "" : "\n\n---\n\n")+md;
      }
      break;  // the first callee found, as OpenSCAD
    }
  }
  if (value.empty())
    return nullptr;
  return {{"contents",{{"kind","markdown"},{"value",value}}},{"range",resolution->range}};
}

json Server::completion(const json &params) {
  using Kind    = doc::Reference::Kind;
  using Context = Completion::Context;
  json result = {{"isIncomplete",false},{"items",json::array()}};
  const auto uri  = params.at("textDocument").at("uri").get<string>();
  const auto i    = _documents.find(uri);
  if (i==_documents.end())
    return result;
  const auto        &doc      = i->second;
  const string_view text      = doc.text;
  const auto        row       = params.at("position").at("line").get<size_t>();
  const auto        line      = lsp::line(text,row);
  if (!line.data())
    return result;  // past the last line
  const auto        start     = static_cast<size_t>(line.data()-text.data());
  const auto        at        = start+byteOffset(line,params.at("position").at("character").get<size_t>());
  const auto        where     = completionAt(text,at);
  if (where.path) {
    result["items"] = pathCompletion(uri,text,*where.path,at,row);
    return result;
  }
  // '<' and '/' open the list in a path only, they are operators elsewhere
  const auto        trigger   = params.value(json::json_pointer("/context/triggerCharacter"),string());
  if (where.context==Context::none || trigger=="<" || trigger=="/")
    return result;
  const bool        statement = where.context==Context::statement;

  // the same position in the last valid document: what is written at the end
  // of a definition belongs to it, unless it is already closed
  const string_view valid     = doc.validText;
  const auto        change    = changed(valid,text);
  auto              offset    = change.old(where.begin);
  if (offset>0 && valid[offset-1]!='}' && valid[offset-1]!=';')
    --offset;
  const auto        before    = valid.substr(0,offset);
  const auto        newline   = before.rfind('\n');
  const doc::Position cursor{
    static_cast<size_t>(count(before.begin(),before.end(),'\n'))+1,
    codePointOffset(newline==string_view::npos ? before : before.substr(newline+1),string_view::npos)
  };
  _completion = {_completion.id+1,uri,cursor,"",Kind::function};

  Hold hold(*this);
  enum ItemKind {TextItem=1,FunctionItem=3,VariableItem=6,ModuleItem=9,PropertyItem=10,KeywordItem=14};
  set<pair<Kind,string>>  found;
  set<string,less<>>      names, hidden;
  auto                    &items = result["items"];
  const json range = {
    {"start",{{"line",row},{"character",utf16Offset(line,where.begin-start)}}},
    {"end",  {{"line",row},{"character",utf16Offset(line,at-start)}}}
  };
  // «order»: the nearest definitions first
  auto add = [&](const string &name, int kind, char order) -> json& {
    names.insert(name);
    json item = {{"label",name},{"kind",kind},{"sortText",order+name}};
    // '$' is not part of a word for every editor
    if (name.front()=='$')
      item["textEdit"] = {{"range",range},{"newText",name}};
    items.push_back(std::move(item));
    return items.back();
  };
  auto define = [&](const doc::Reference &r, char order) {
    // no modules in an expression, no functions as statements: not even as
    // plain names of the text
    if ((r.kind==Kind::module && !statement) || (r.kind==Kind::function && statement) || r.kind==Kind::argument) {
      hidden.insert(r.name);
      return;
    }
    if (!found.insert({r.kind,r.name}).second)
      return;
    auto &item = add(r.name,r.kind==Kind::module ? ModuleItem : r.kind==Kind::function ? FunctionItem : VariableItem,order);
    item["data"] = {_completion.id,static_cast<int>(r.kind)};
    if (order=='3' && r.kind==Kind::module && _deprecatedModules.count(r.name))
      item["tags"] = {1};
  };

  const auto *document = doc.document.get();
  if (where.call) {
    const auto &call = *where.call;
    _completion.callee      = call.name;
    _completion.calleeKind  = call.function ? Kind::function : Kind::module;
    const auto callees = callee();
    // the first callee found, as OpenSCAD; the first parameters are bound to
    // the positional arguments
    const auto list = callees.empty() ? vector<const doc::Reference*>() : parameters(callees.front());
    for (auto p=call.positional; p<list.size(); ++p) {
      const auto &r = *list[p];
      if (call.named.count(r.name))
        continue;
      const auto index  = to_string(p);
      const auto text   = call.assigned ? r.name : r.name+"=";
      json item = {
        {"label",r.name+"="},
        {"kind",PropertyItem},
        {"insertText",text},
        // before the other names, in the order of the definition
        {"sortText","-"+string(index.size()<3 ? 3-index.size() : 0,'0')+index},
        {"data",{_completion.id,static_cast<int>(Kind::argument)}}
      };
      if (r.name.front()=='$')
        item["textEdit"] = {{"range",range},{"newText",text}};
      if (!r.value.empty()) {
        if (_labelDetails)
          item["labelDetails"] = {{"description",r.value}};
        else
          item["detail"] = r.value;
      }
      items.push_back(std::move(item));
    }
  }
  if (document) {
    // the functions and modules whose body contains the position
    auto together = [&](const doc::Reference &variable) {
      for (const auto &r: document->references)
        if (r.definition && r.kind!=Kind::variable && contains(r.body,variable.range.start) && !contains(r.body,cursor))
          return false;
      return true;
    };
    for (const auto &r: document->references)
      if (r.definition ? r.local && contains(r.scope,cursor)
          // 'let' and 'for' variables: their scope is not known, so the ones
          // before the position in the same function or module
          : r.kind==Kind::variable && !r.value.empty() && tie(r.range.start.line,r.range.start.column)<=tie(cursor.line,cursor.column) && together(r))
        define(r,'0');
  }
  // global definitions: the private ones only in their file
  const auto  *builtin  = builtins();
  const auto  prefix    = cli::private_prefix();
  auto global = [&](const Document *d, bool variables) {
    for (const auto &r: d->references)
      if (r.definition && !r.local && (r.kind==Kind::variable)==variables && (d==document || prefix.empty() || r.name.compare(0,prefix.size(),prefix)!=0))
        define(r,d==document ? '1' : d==builtin ? '3' : '2');
  };
  for (const auto *d: scope(document,false))
    global(d,true);
  for (const auto *d: scope(document,true)) {
    global(d,false);
    // dynamic scope, see dynamic()
    for (const auto &r: d->references)
      if (r.name.front()=='$' && r.kind==Kind::variable && (r.definition || !r.value.empty()))
        define(r,d==document ? '1' : '2');
  }
  static const set<string,less<>> statements  = {"assert","each","echo","else","for","function","if","include","let","module","use"};
  static const set<string,less<>> expressions = {"assert","each","echo","else","false","for","function","if","let","true","undef"};
  for (const auto &keyword: statement ? statements : expressions)
    if (!names.count(keyword))
      add(keyword,KeywordItem,'4');
  // names not in the last valid document yet, i.e. the parameters of the
  // function being written
  if (!doc.valid)
    for (const auto name: namesIn(text,change.begin,change.after,at))
      if (!names.count(name) && !hidden.count(name) && !statements.count(name) && !expressions.count(name) && name!="$")
        add(string(name),TextItem,'5');
  return result;
}

json Server::pathCompletion(const string &uri, string_view text, const Completion::Path &path, size_t at, size_t row) const {
  // the directory already written, and the name that is replaced
  const auto  slash     = text.substr(path.begin,at-path.begin).rfind('/');
  const auto  begin     = slash==string_view::npos ? path.begin : path.begin+slash+1;
  const auto  end       = min(text.find('/',at),path.end);
  const auto  directory = fs::u8path(string(text.substr(path.begin,begin-path.begin)));
  const auto  line      = lsp::line(text,row);
  const auto  start     = static_cast<size_t>(line.data()-text.data());
  const json  range     = {
    {"start",{{"line",row},{"character",utf16Offset(line,begin-start)}}},
    {"end",  {{"line",row},{"character",utf16Offset(line,end-start)}}}
  };
  // next to the document (if it has a path), then the libraries
  const auto  current = uriToPath(uri);
  vector<fs::path> bases;
  if (current)
    bases.push_back(current->parent_path());
  // what is outside the libraries would only be noise
  const auto  first   = directory.empty() ? string() : directory.begin()->u8string();
  if (!directory.is_absolute() && first!="." && first!="..")
    bases.insert(bases.end(),_libraries.begin(),_libraries.end());

  // by name: a file found twice is the first one for OpenSCAD too
  map<pair<bool,string>,json> found;
  for (size_t b=0; b<bases.size(); ++b) {
    const bool  library = !current || b>0;
    error_code  error;
    for (fs::directory_iterator i(bases[b]/directory,error), none; !error && i!=none; i.increment(error)) {
      const auto  name    = i->path().filename().u8string();
      error_code  unreadable;
      const bool  folder  = i->is_directory(unreadable);
      if (name.front()=='.' || (!folder && (i->path().extension()!=".scad" || !i->is_regular_file(unreadable))))
        continue;
      // a name that is not UTF-8 can't be sent
      try {
        json(name).dump();
      } catch(const json::type_error&) {
        continue;
      }
      // the document itself
      if (current && !folder && i->path().filename()==current->filename() && fs::equivalent(i->path(),*current,unreadable))
        continue;
      json item = {
        {"label",name},
        {"kind",folder ? 19 : 17},
        {"sortText",(library ? '1' : '0')+name},
        {"textEdit",{{"range",range},{"newText",folder || path.closed ? name : name+">"}}}
      };
      if (library) {
        const auto origin = bases[b].generic_u8string();
        if (_labelDetails)
          item["labelDetails"] = {{"description",origin}};
        else
          item["detail"] = origin;
      }
      found.emplace(pair{folder,name},std::move(item));
    }
  }
  auto items = json::array();
  for (auto &[name,item]: found)
    items.push_back(std::move(item));
  return items;
}

vector<Server::Target> Server::callee() {
  // no valid document yet: the built-ins only
  if (const auto i = _documents.find(_completion.uri); i!=_documents.end() && i->second.document)
    return lookup(i->second.document.get(),_completion.callee,{_completion.calleeKind},_completion.position);
  if (const auto *builtin = builtins())
    return lookup(builtin,_completion.callee,{_completion.calleeKind},doc::Position{0,0});
  return {};
}

json Server::completionResolve(json item) {
  using Kind = doc::Reference::Kind;
  const auto data = item.find("data");
  // keywords, and items of an older completion
  if (data==item.end() || !data->is_array() || data->size()!=2 || data->at(0)!=_completion.id)
    return item;
  const auto i = _documents.find(_completion.uri);
  if (i==_documents.end())
    return item;
  Hold hold(*this);
  const auto  *document = i->second.document.get();
  auto        name      = item.at("label").get<string>();
  const auto  kind      = static_cast<Kind>(data->at(1).get<int>());
  vector<Target> targets;
  if (kind==Kind::argument) {
    name.pop_back();  // '='
    if (const auto callees = callee(); !callees.empty())
      for (const auto *r: parameters(callees.front()))
        if (r->name==name)
          targets.push_back(target(callees.front().document,r));
  } else if (document)
    targets = lookup(document,name,{kind},_completion.position);
  else if (const auto *builtin = builtins())
    targets = lookup(builtin,name,{kind},doc::Position{0,0});
  if (targets.empty() && document && kind==Kind::variable)
    targets = dynamic(document,name);
  if (auto value = describe(targets); !value.empty())
    item["documentation"] = {{"kind","markdown"},{"value",value}};
  return item;
}

optional<json> Server::fileDefinition(const json &params) const {
  auto i = _documents.find(params.at("textDocument").at("uri").get<string>());
  if (i==_documents.end())
    return nullopt;
  const auto line   = params.at("position").at("line").get<size_t>();
  const auto text   = lsp::line(i->second.text,line);
  const auto found  = filePathAt(text,byteOffset(text,params.at("position").at("character").get<size_t>()));
  if (!found)
    return nullopt;
  const auto path = string(text.substr(found->begin,found->end-found->begin));
  // next to the document, as the parser does (an absolute source or path
  // takes the place of what precedes it)
  error_code          error;
  optional<fs::path>  file = fs::canonical(cli::srcRoot()/i->second.source.parent_path()/path,error);
  if (error || !fs::is_regular_file(*file,error))
    file = searchLibraries(path);
  if (!file)
    return json();
  const json top    = {{"line",0},{"character",0}};
  const json start  = {{"start",top},{"end",top}};
  if (!_linkSupport)
    return json::array({{{"uri",pathToUri(*file)},{"range",start}}});
  // the whole path underlined, not just the word under the cursor
  return json::array({{
    {"originSelectionRange",{
      {"start",{{"line",line},{"character",utf16Offset(text,found->begin)}}},
      {"end",  {{"line",line},{"character",utf16Offset(text,found->end)}}}
    }},
    {"targetUri",pathToUri(*file)},
    {"targetRange",start},
    {"targetSelectionRange",start}
  }});
}

json Server::definition(const json &params) {
  if (auto file = fileDefinition(params))
    return *file;
  // the targets must survive the lookups after the first
  Hold hold(*this);
  auto resolution = resolve(params);
  if (!resolution || resolution->targets.empty())
    return nullptr;
  auto result = json::array();
  for (const auto &t: resolution->targets)
    if (const auto *txt = text(t.document))
      result.push_back({{"uri",uri(t.document)},{"range",range(lsp::lines(*txt),t.definition->range)}});
  // i.e. only built-ins: no file to open
  if (result.empty())
    return nullptr;
  return result;
}

const string *Server::text(const Document *document) const {
  for (const auto &[uri,doc]: _documents)
    if (doc.document.get()==document)
      return &doc.text;
  for (const auto &[source,dep]: _dependencies)
    if (dep.document.get()==document)
      return &dep.text;
  return nullptr;
}

string Server::uri(const Document *document) const {
  for (const auto &[uri,doc]: _documents)
    if (doc.document.get()==document)
      return uri;
  return pathToUri(document->source.is_absolute() ? document->source : cli::srcRoot()/document->source);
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
