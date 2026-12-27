/*
 * OpenSCAD listener
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
// private
#include "listener.h"
// public
#include <scad/document.h>
#include <SCADLexer.h>
// components
#include <commons/error_info.h>
#include <commons/utils.h>
// system
#include <regex>

using namespace std;
using StyleFactory = Singleton<scad::doc::style::Factory>;

namespace fs=std::filesystem;

namespace {

/*
 * position just after the last character of «token»: tokens spanning more
 * lines (multi-line strings and comments) are taken into account, columns
 * are counted in Unicode code points
 */
doc::Position endOf(const antlr4::Token *token) {
  doc::Position p{token->getLine(),token->getCharPositionInLine()};
  if (token->getType()==antlr4::Token::EOF)
    return p;
  for (auto c: token->getText()) {
    if (c=='\n') {
      ++p.line;
      p.column = 0;
    } else if ((static_cast<unsigned char>(c) & 0xC0)!=0x80)  // UTF-8 lead bytes only
      ++p.column;
  }
  return p;
}

doc::Range rangeOf(const antlr4::Token *token) {
  return {{token->getLine(),token->getCharPositionInLine()},endOf(token)};
}

doc::Range rangeOf(const antlr4::ParserRuleContext *ctx) {
  const auto *start = ctx->getStart();
  const auto *stop  = ctx->getStop();
  doc::Position begin{start->getLine(),start->getCharPositionInLine()};
  // empty rules have their stop token before the start one
  if (!stop || stop->getTokenIndex()<start->getTokenIndex())
    return {begin,begin};
  return {begin,endOf(stop)};
}

/**
 * return the first annotation on the left of the current token (but NOT THE ROOT).
 *
 * The algorithm is based on BufferedTokenStream::getHiddenTokensToLeft(),
 * returning a collection of off DEFAULT_TOKEN_CHANNEL (hidden) tokens left-side
 * of the current context and up to the first token found on DEFAULT_TOKEN_CHANNEL
 * or EOF.
 *
 * NOTE: we exclude from the result the root comment.
 */
string prevAnnoData(antlr4::BufferedTokenStream *stream, const antlr4::ParserRuleContext *ctx) {
  auto factory      = StyleFactory::instance();
  // start token in current context
  auto firstToken   = ctx->getStart();
  // index from which start searching
  auto startIndex   = firstToken->getTokenIndex();
  // list of tokens from the COMMENTS channel with an index value preceding the start index
  auto leftComments = stream->getHiddenTokensToLeft(startIndex, scad::SCADLexer::COMMENTS);
  // search for usable annotation FROM THE END (i.e. from the nearest to our first token)
  for(auto i=leftComments.rbegin(); i!=leftComments.rend(); ++i) {
    // we exclude the root token that is always used by the package item
    if (const auto *token = *i; token->getTokenIndex()>0) {
      // we use the style factory as a sentinel for distinguish a normal
      // comment from an annotation (a decorated comment)
      if (auto comment = token->getText(); factory(comment)) {
        // we return the nearest comment on the left with a known decoration
        return comment;
      }
    }
  }
  return {};
}

/**
 * The root annotation is the 0-indexed token text conforming the annotation decoration.
 * When not found or not conformed the empty string is returned.
 */
string rootAnnoData(const antlr4::BufferedTokenStream *stream) {
  auto factory  = StyleFactory::instance();
  // first token must belong to the COMMENTS channel
  if (const auto *token = stream->get(0); token && token->getChannel()==scad::SCADLexer::COMMENTS) {
    auto comment = token->getText();
    if (factory(comment))
      return comment;
  }
  return {};
}

/**
 * return the first annotation on the right of the current token.
 *
 * The algorithm is based on BufferedTokenStream::getHiddenTokensToRight(),
 * returning a collection of off DEFAULT_TOKEN_CHANNEL (hidden) tokens right-side
 * of the current context and up to the first token found on DEFAULT_TOKEN_CHANNEL.
 *
 * NOTE: in such conditions no need to check/exclude the root comment.
 */
string nextAnnoData(antlr4::BufferedTokenStream *stream, const antlr4::ParserRuleContext *ctx) {
  auto factory    = StyleFactory::instance();
  // ending token in current context
  auto lastToken  = ctx->getStop();
  // index from which start searching
  auto startIndex = lastToken->getTokenIndex();
  // list of tokens from the COMMENTS channel with an index value following the start index
  auto rightComments  = stream->getHiddenTokensToRight(startIndex,scad::SCADLexer::COMMENTS);
  // search for usable annotation FROM THE START (i.e. from the nearest to our last token)
  for(const auto *token:rightComments) {
    // we use the style factory as a sentinel for distinguish a normal
    // comment from an annotation (a decorated comment)
    if (auto comment = token->getText(); factory(comment)) {
      // we return the nearest comment on the right with a known decoration
      return comment;
    }
  }
  return {};
}

void reference(Document &document, ::doc::Reference::Kind kind, antlr4::tree::TerminalNode *id, const std::string &value={}) {
  if (!id)
    return;
  ::doc::Reference ref{kind,id->getText(),rangeOf(id->getSymbol())};
  ref.value = value;
  document.references.push_back(std::move(ref));
}

/*
 * the name of a user module instantiation, nullptr for if/else and for the
 * module ids that are keywords (for, let, assert, echo, each)
 */
antlr4::tree::TerminalNode *instantiated(scad::SCADParser::Module_instContext *inst) {
  auto *id = inst->module_id();
  return id ? id->ID() : nullptr;
}

/*
 * true when «inst» is a 'for' or 'let' instantiation, whose named arguments
 * are the variables of its child
 */
bool binding(scad::SCADParser::Module_instContext *inst) {
  auto *id = inst->module_id();
  return id && (id->FOR() || id->LET());
}

/*
 * the scope a definition is visible in: a child block, the body of a module
 * definition (a block, or any other statement), nullptr when global. A block
 * as statement is no scope (OpenSCAD), but the body of a module.
 */
antlr4::ParserRuleContext *scopeOf(antlr4::ParserRuleContext *ctx) {
  using Parser = scad::SCADParser;
  for (auto *p = dynamic_cast<antlr4::ParserRuleContext*>(ctx->parent); p; p = dynamic_cast<antlr4::ParserRuleContext*>(p->parent)) {
    if (dynamic_cast<Parser::Child_blockContext*>(p) || dynamic_cast<Parser::Module_defContext*>(p))
      return p;
    if (auto *block = dynamic_cast<Parser::BlockContext*>(p))
      if (p->parent && dynamic_cast<Parser::Module_defContext*>(p->parent->parent))
        return block;
  }
  return nullptr;
}

/*
 * records a definition, visible in its scope (see scopeOf()): global when
 * there is none
 */
void definition(Document &document, ::doc::Reference::Kind kind, antlr4::tree::TerminalNode *id, antlr4::ParserRuleContext *ctx, antlr4::ParserRuleContext *body, const std::string &value={}) {
  ::doc::Reference ref{kind,id->getText(),rangeOf(id->getSymbol())};
  ref.definition  = true;
  ref.body        = rangeOf(body);
  ref.value       = value;
  if (auto *scope = scopeOf(ctx)) {
    ref.local = true;
    ref.scope = rangeOf(scope);
  }
  document.references.push_back(std::move(ref));
}

/*
 * the call a positional argument made only of a name belongs to, with its
 * position among the positional arguments: «lookup» → expr → argument →
 * arguments → function call or module instantiation
 */
void positional(::doc::Reference &ref, scad::SCADParser::LookupContext *lookup) {
  using Parser = scad::SCADParser;
  auto *expr = dynamic_cast<Parser::ExprContext*>(lookup->parent);
  if (!expr || expr->children.size()!=1)
    return;
  auto *argument  = dynamic_cast<Parser::ArgumentContext*>(expr->parent);
  auto *arguments = argument ? dynamic_cast<Parser::ArgumentsContext*>(argument->parent) : nullptr;
  if (!arguments)
    return;
  auto *call = arguments->parent;
  if (auto *f = dynamic_cast<Parser::Function_callContext*>(call); f && f->ID()) {
    ref.calleeKind  = ::doc::Reference::Kind::function;
    ref.callee      = f->ID()->getText();
  } else if (auto *m = dynamic_cast<Parser::Module_instContext*>(call); m && instantiated(m)) {
    ref.calleeKind  = ::doc::Reference::Kind::module;
    ref.callee      = instantiated(m)->getText();
  } else
    return;
  ref.position = 0;
  for (auto *a: arguments->argument()) {
    if (a==argument)
      break;
    if (!a->assignment())
      ++ref.position;
  }
}

/*
 * true when «assignment» is a statement (a variable definition), at any level
 * or in a child block
 */
bool statement(const scad::SCADParser::AssignmentContext *assignment) {
  using Parser = scad::SCADParser;
  return dynamic_cast<Parser::StatContext*>(assignment->parent) || dynamic_cast<Parser::Child_blockContext*>(assignment->parent);
}

/*
 * records a parameter definition: visible only in its function or module
 */
void parameter(Document &document, antlr4::tree::TerminalNode *id, antlr4::ParserRuleContext *def, antlr4::ParserRuleContext *body, const std::string &value={}) {
  ::doc::Reference ref{::doc::Reference::Kind::variable,id->getText(),rangeOf(id->getSymbol())};
  ref.definition  = true;
  ref.local       = true;
  ref.body        = rangeOf(body);
  ref.value       = value;
  ref.scope       = rangeOf(def);
  document.references.push_back(std::move(ref));
}

}

namespace scad {

Listener::Listener(const path &pkg_source,antlr4::BufferedTokenStream *s, Document::Id doc_id, ::doc::Graph &graph)
: _tokens(s), _pkg_path(pkg_source), _document(make_unique<::Document>(pkg_source,doc_id)), _graph(graph) {
}

void Listener::enterPkg(Parser::PkgContext *ctx) {
  curr_package = new doc::Package(_pkg_path);
  curr_package->range     = rangeOf(ctx);
  curr_package->selection = {curr_package->range.start,curr_package->range.start};
  curr_item.push(::doc::Item::Owner(curr_package));

  // annotate if any root comment
  if (auto data = rootAnnoData(_tokens); !data.empty())
    annotate(curr_package, data);
}

void Listener::exitPkg(Parser::PkgContext *ctx) {
  auto &pkg  = curr_item.top();
#ifndef NDEBUG
  auto key  = pkg->documentKey();
#endif // NDEBUG

  if (auto [i,success] = _document->index.emplace(move(pkg)); !success)
    throw std::domain_error(error::info("Duplicate key «"+(*i)->documentKey()+"» in same document"));
  curr_item.pop();
  curr_package  = nullptr;
}

void Listener::enterIncl(Parser::InclContext *ctx) {
  try {
    // change into directory of the current package
    cwd pwd(_pkg_path.parent_path());

    string      inc_file = ctx->FILE()->getText();
    fs::path    inc_path = inc_file.substr(1,inc_file.length()-2); // eliminates angular brackets
    error_code  error;  // we manage fs error: no need for exception here...
    auto        inc_canonical = fs::canonical(inc_path,error);

    if (!static_cast<bool>(error) && is_sub_of(inc_canonical,cli::srcRoot())) {
      auto requisite = fs::relative(inc_canonical,cli::srcRoot());
      curr_package->includes.emplace((requisite.parent_path()/requisite.stem()).generic_string());
    } else
      unresolved(ctx->FILE(),doc::Package::Unresolved::Kind::include,error ? fs::path() : inc_canonical);
  } catch(...) {
    throw_with_nested(runtime_error(ERR_CALL(ctx)));
  }
}

void Listener::enterUse(SCADParser::UseContext *ctx) {
  // change into directory of the current package
  cwd pwd(_pkg_path.parent_path());

  string      use_file = ctx->FILE()->getText();
  fs::path    use_path = use_file.substr(1,use_file.length()-2); // eliminates angular brackets
  error_code  error;  // we manage fs error: no need for exception here...
  auto        use_canonical = fs::canonical(use_path,error);

  if (!static_cast<bool>(error) && is_sub_of(use_canonical,cli::srcRoot())) {
    auto requisite = fs::relative(use_canonical,cli::srcRoot());
    curr_package->uses.emplace((requisite.parent_path()/requisite.stem()).generic_string());
  } else
    unresolved(ctx->FILE(),doc::Package::Unresolved::Kind::use,error ? fs::path() : use_canonical);
}

void Listener::enterFunction_def(Parser::Function_defContext *ctx) {
  auto identifier = ctx->ID()->getText();
  bool nested     = dynamic_cast<doc::Module*>(curr_item.top().get())!=nullptr;
  auto item       = new doc::Function(identifier,nested);
  definition(*_document,::doc::Reference::Kind::function,ctx->ID(),ctx,ctx);
  item->parent    = curr_package;
  item->range     = rangeOf(ctx);
  item->selection = rangeOf(ctx->ID()->getSymbol());
  assert(curr_package);
  curr_item.emplace(item);
}

void Listener::exitFunction_def(Parser::Function_defContext *ctx)  {
  auto &func = curr_item.top();
#ifndef NDEBUG
  auto key  = func->documentKey();
#endif // NDEBUG

  // annotate if any comment just before function definition
  if (auto data  = prevAnnoData(_tokens, ctx); !data.empty())
    annotate(func.get(), data);
  if (!func->nested && !func->privateId()) {
    // duplicates are recorded: the command line treats them as fatal
    if (auto [i,success] = _document->index.emplace(move(func)); !success)
      _document->errors.push_back(error::info("Duplicate key «"+(*i)->documentKey()+"» in same document"));
  } else
    _document->undocumented.push_back(move(func));
  curr_item.pop();
}

void Listener::enterModule_def(Parser::Module_defContext * ctx) {
  auto identifier = ctx->ID()->getText();
  bool nested     = dynamic_cast<doc::Module*>(curr_item.top().get());
  auto item       = make_unique<doc::Module>(identifier,nested);
  definition(*_document,::doc::Reference::Kind::module,ctx->ID(),ctx,ctx);
  assert(curr_package);
  item->parent    = curr_package;
  item->range     = rangeOf(ctx);
  item->selection = rangeOf(ctx->ID()->getSymbol());
  curr_item.emplace(item.release());
}

void Listener::exitModule_def(Parser::Module_defContext * ctx) {
  auto &mod = curr_item.top();
#ifndef NDEBUG
  auto  key = mod->documentKey();
#endif // NDEBUG

  // annotate if any comment just before module definition
  if (auto data  = prevAnnoData(_tokens, ctx); !data.empty())
    annotate(mod.get(), data);
  if (!mod->nested && !mod->privateId()) {
    if (auto [i,success] = _document->index.emplace(move(mod)); !success)
      _document->errors.push_back(error::info("Key «"+(*i)->documentKey()+"» already present in document"));
  } else
    _document->undocumented.push_back(move(mod));
  curr_item.pop();
}


void Listener::enterParameter(Parser::ParameterContext *ctx) {
  assert(curr_parameter.get()==nullptr);
  curr_parameter  = make_unique<::doc::Parameter>();
  // the trailing comma is not part of the parameter
  if (ctx->lookup())
    curr_parameter->range = rangeOf(ctx->lookup());
  else
    curr_parameter->range = rangeOf(ctx->assignment());
}

void Listener::exitParameter(Parser::ParameterContext *ctx) {
#ifndef NDEBUG
  auto PACKAGE  = curr_package->name;
  auto ITEM     = curr_item.top()->name;
  auto TYPE     = curr_item.top()->type;
  auto PARAM    = curr_parameter->name;
  auto LEFT     = prevAnnoData(_tokens, ctx);
  auto RIGHT    = nextAnnoData(_tokens, ctx);
#endif // NDEBUG
  if (!curr_item.empty()) {
    if (auto data = cli::orthodox() ? prevAnnoData(_tokens, ctx) : nextAnnoData(_tokens, ctx); !data.empty())
      annotate(curr_parameter.get(),data);
    curr_item.top()->parameters.push_back(move(curr_parameter));
  }
}

void Listener::enterLookup(Parser::LookupContext *ctx) {
  auto value = ctx->ID()->getText();
  if (auto *param = dynamic_cast<Parser::ParameterContext*>(ctx->parent))
    parameter(*_document,ctx->ID(),dynamic_cast<antlr4::ParserRuleContext*>(param->parent),ctx);
  else {
    ::doc::Reference ref{::doc::Reference::Kind::variable,value,rangeOf(ctx->ID()->getSymbol())};
    positional(ref,ctx);
    _document->references.push_back(std::move(ref));
  }
  if (curr_parameter) {
    if (dynamic_cast<Parser::ParameterContext*>(ctx->parent)) {
      curr_parameter->name      = value;
      curr_parameter->selection = rangeOf(ctx->ID()->getSymbol());
    }
  }
}

void Listener::enterAssignment(Parser::AssignmentContext *ctx) {
  auto id       = ctx->ID()->getText();
  auto defaults = ctx->expr()->getText();
  // named arguments are recorded by enterArgument()
  if (auto *param = dynamic_cast<Parser::ParameterContext*>(ctx->parent))
    parameter(*_document,ctx->ID(),dynamic_cast<antlr4::ParserRuleContext*>(param->parent),ctx,defaults);
  else if (statement(ctx))
    definition(*_document,::doc::Reference::Kind::variable,ctx->ID(),ctx,ctx,defaults);
  else if (!dynamic_cast<Parser::ArgumentContext*>(ctx->parent))
    reference(*_document,::doc::Reference::Kind::variable,ctx->ID(),defaults);
  if (statement(ctx)) {
    // a variable of a child block is local to it, as a nested one
    auto nested   = dynamic_cast<doc::Module*>(curr_item.top().get())!=nullptr
                 || dynamic_cast<Parser::Child_blockContext*>(ctx->parent)!=nullptr;
    auto variable = new doc::Variable(id,defaults,nested);
    assert(curr_package);
    variable->parent        = curr_package;
    variable->range         = rangeOf(ctx);
    variable->selection     = rangeOf(ctx->ID()->getSymbol());
    curr_variable.push(::doc::Item::Owner(variable));
  } else if (curr_parameter) {
    curr_parameter->name      = id;
    curr_parameter->defaults  = defaults;
    curr_parameter->selection = rangeOf(ctx->ID()->getSymbol());
  }
}

void Listener::exitAssignment(Parser::AssignmentContext *ctx) {
  if (statement(ctx) && curr_variable.size()) {
    auto &var = curr_variable.top();
    if (auto data = prevAnnoData(_tokens, ctx); !data.empty())
      annotate(var.get(),data);
    if (!var->nested && !var->privateId()) {
      if (auto [i,success] = _document->index.emplace(move(var)); !success)
        _document->errors.push_back(error::info("Key «"+(*i)->documentKey()+"» already present in document"));
    } else
      _document->undocumented.push_back(move(var));
    curr_variable.pop();
  }
}

void Listener::enterFunction_call(Parser::Function_callContext *ctx) {
  reference(*_document,::doc::Reference::Kind::function,ctx->ID());
}

void Listener::enterModule_inst(Parser::Module_instContext *ctx) {
  // if/else and the module ids that are keywords have no ID
  reference(*_document,::doc::Reference::Kind::module,instantiated(ctx));
}

void Listener::enterArgument(Parser::ArgumentContext *ctx) {
  auto assignment = ctx->assignment();
  if (!assignment)
    return;
  // argument → arguments → call (echo and assert have no ID)
  auto *call = ctx->parent ? ctx->parent->parent : nullptr;
  // the variables of 'for' and 'let' are plain variables
  if (auto *m = dynamic_cast<Parser::Module_instContext*>(call); m && binding(m)) {
    reference(*_document,::doc::Reference::Kind::variable,assignment->ID(),assignment->expr()->getText());
    return;
  }
  ::doc::Reference ref{::doc::Reference::Kind::argument,assignment->ID()->getText(),rangeOf(assignment->ID()->getSymbol())};
  ref.value = assignment->expr()->getText();
  if (auto *f = dynamic_cast<Parser::Function_callContext*>(call); f && f->ID()) {
    ref.calleeKind  = ::doc::Reference::Kind::function;
    ref.callee      = f->ID()->getText();
  } else if (auto *m = dynamic_cast<Parser::Module_instContext*>(call); m && instantiated(m)) {
    ref.calleeKind  = ::doc::Reference::Kind::module;
    ref.callee      = instantiated(m)->getText();
  }
  _document->references.push_back(move(ref));
}

void Listener::unresolved(antlr4::tree::TerminalNode *file, doc::Package::Unresolved::Kind kind, const fs::path &canonical) {
  using Reason = doc::Package::Unresolved::Reason;
  auto text = file->getText();
  curr_package->unresolved.push_back({
    text.substr(1,text.length()-2),
    rangeOf(file->getSymbol()),
    canonical.empty() ? Reason::missing : Reason::outside,
    kind,
    canonical
  });
}

}
