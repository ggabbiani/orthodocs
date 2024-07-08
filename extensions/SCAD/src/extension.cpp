/*
 * language extension definition
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// private
#include "listener.h"
#ifdef ODOX_SCAD_VISITORS
#include "visitor.h"
#endif // ODOX_SCAD_VISITORS

// public
#include <scad/extension.h>
#include <SCADLexer.h>
#include <SCADParser.h>

// components
#include <commons/config.h>
#include <commons/globals.h>
#include <commons/utils.h>

using namespace std;
using namespace antlr4;

namespace fs=std::filesystem;
namespace xref=::doc::xref;

namespace {

class ErrorHandler : public BaseErrorListener {
  void syntaxError(Recognizer *recognizer, Token * offendingSymbol, size_t line, size_t charPositionInLine,
    const string &msg, exception_ptr e) override;
};

void ErrorHandler::syntaxError(Recognizer *recognizer, Token * offendingSymbol, size_t line, size_t charPositionInLine, const std::string &msg, std::exception_ptr e) {
  ostringstream s;
  s << "Grammar(" << recognizer->getGrammarFileName() << ") Line(" << line << ":" << charPositionInLine << ") Error(" << msg << ')';
  throw std::invalid_argument(s.str());
}

ErrorHandler handler;

} // namespace

namespace scad {

const array<Extension::Slot,4> Extension::slot{{
  {"function",  [](const ::doc::Item *item) {return item->name+"()";},            regex("([a-zA-Z_][a-zA-Z0-9_]*)\\(\\)"    )},
  {"module",    [](const ::doc::Item *item) {return item->name+"{}";},            regex("([a-zA-Z_][a-zA-Z0-9_]*)\\{\\}"    )},
  {"package",   [](const ::doc::Item *item) {return item->type+' '+item->name;},  regex("package ([a-zA-Z_][a-zA-Z0-9_]*)"  )},
  {"variable",  [](const ::doc::Item *item) {return item->type+' '+item->name;},  regex("variable ([a-zA-Z_][a-zA-Z0-9_]*)" )}
}};

void Extension::analyze(Annotation &anno) const {
  for_each(slot.begin(),slot.end(),[&anno,this](const Slot &sl) {
    auto &data  = anno.data();
    auto t      = data.c_str();
    cmatch match;
    while (regex_search(t, match, sl.regularExpression)) {
      auto offset   = (t-data.c_str());
      auto pos      = match.position(0)+offset;
      auto len      = (analytic::Data::Size)match.length(0);
      auto analysis = make_unique<xref::Analysis>(
        pos,                                                    // position
        len,                                                    // length
        data.substr(pos,match.length(0)),                       // token to be substituted with reference
        data.substr(match.position(1)+offset,match.length(1))   // literal to be searched for in the exclusion vocabulary
      );
      // spdlog::trace("Adding analytic data token {}",analysis->token);
      add(anno,analysis.release());
      t += pos+len;
    }
  });
}

Extension::Extension() : language::Extension(ID) {
  ANTLRInputStream  in;
  SCADLexer         lexer(&in);
  auto              &vocabulary = lexer.getVocabulary();
  for(auto i=1;i<=vocabulary.getMaxTokenType();++i) {
    auto literal = vocabulary.getLiteralName(i);
    if (literal.size())
      _vocabulary.emplace(literal.substr(1,literal.length()-2));
  }
}

Document::Owner Extension::parse(const fs::path &source, Document::Id id, ::doc::Graph &graph) const {
  // change to source root
  cwd source_root(cli::srcRoot());
  ifstream          is(source);
  ANTLRInputStream  in(is);
  SCADLexer         lexer(&in);

  CommonTokenStream tokens(&lexer);
  SCADParser        parser(&tokens);

  // error management - FIXME: set once before this call
  parser.removeErrorListeners();
  parser.addErrorListener(&handler);
  // parsing
  auto tree = parser.pkg();

#ifndef ODOX_SCAD_VISITORS

  // source parse listener
  Listener  listener(source,&tokens,id,graph);
  // parse tree depth-first traverse
  tree::ParseTreeWalker  walker;
  // creation of the document
  walker.walk(&listener,tree);
  return listener.releaseDocument();

#else // ODOX_SCAD_VISITORS

  Visitor visitor(source,&tokens);
  visitor.visitPkg(tree);
  return visitor.releaseDocument();

#endif // ODOX_SCAD_VISITORS
}

const char *Extension::sourcePostfix() const {
  return ".scad";
}

language::Extension *Extension::builder(string_view language_id) {
  return (language_id==ID) ? &Singleton<Extension>::instance() : nullptr;
}

auto Extension::createGraph(const Document::List &docs) const -> GraphOwner {
  GraphOwner  graph = make_unique<Graph>();
  // until we modify the id used for node mapping by the 'varia' graph class
  // we need a map between node ids and package names
  map<::doc::Name,Graph::Id,std::less<>> id;
  // node insertion
  for(const auto &doc: docs) {
    auto package = (scad::doc::Package*)::Document::Header<scad::doc::Package>(*doc);
    id[package->name]  = graph->add(package);
  }
  // edge insertion
  for(const auto &doc: docs) {
    auto package = (scad::doc::Package*)::Document::Header<scad::doc::Package>(*doc);
    spdlog::trace("Package {}",package->name);
    // includes
    for(auto inc: package->includes) {
      spdlog::trace("\tincluding {} ... ",inc);
      graph->add(id[package->name],id[inc],"include");
    }
    // uses
    for(auto use: package->uses) {
      spdlog::trace("\tusing {} ... ",use);
      graph->add(id[package->name],id[use],"use");
    }
  }
  return graph;
}

} // namespace scad

extern "C" {

language::Extension::Builder scad_builder = scad::Extension::builder;

}
