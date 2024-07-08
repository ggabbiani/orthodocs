/*
 * Document graph header
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "commons/dgraph.h"
#include "commons/globals.h"

#include <memory>

using namespace std;

namespace fs  = std::filesystem;

namespace doc {

Graph::Graph(const string &subject) : _subject(subject)  {
}

auto Graph::add(const VertexData::Item *item) -> Id {
  return _alist.add_vertex(VertexData{item});
}

auto Graph::add(Id from, Id to, const EdgeData::Type &type) -> Id {
  return _alist.add_edge(from,to,EdgeData{type});
}

auto Graph::vertex(Id i) const -> const VertexData& {
  return _alist.vertex_data(i);
}

auto Graph::vertices() const -> IdSet {
  return _alist.vertex_ids();
}

auto Graph::edges() const -> IdSet {
  return _alist.edge_ids();
}

auto Graph::edge(Id i) const -> const EdgeData& {
  return _alist.edge_data(i);
}

auto Graph::source(Id edge_id) const -> const VertexData& {
  auto src = _alist.edge_source_vertex_id(edge_id);
  return vertex(src);
}

auto Graph::target(Id edge_id) const -> const VertexData& {
  auto tgt = _alist.edge_target_vertex_id(edge_id);
  return vertex(tgt);
}

auto Graph::link(Id edge_id) const -> std::tuple<const VertexData::Item*,const EdgeData::Type&,const VertexData::Item*> {
  return {source(edge_id).item,edge(edge_id).type,target(edge_id).item};
}

GraphOwner Graph::vertexContext(const VertexData::Item *item) const {
  map<::doc::Name,Graph::Id,std::less<>>  vertices;
  map<string,Graph::Id,std::less<>>       edges;
  auto ctx = make_unique<Graph>("Context");
  for(auto id: this->edges()) {
    auto [source, type, target] = link(id);
    if ((source == item) || (target == item)) {
      Graph::Id s_id;
      if (auto found = vertices.find(source->name); found==vertices.end()) {
        s_id                    = ctx->add(source);
        vertices[source->name]  = s_id;
      } else
        s_id  = found->second;
      Graph::Id t_id;
      if (auto found = vertices.find(target->name); found==vertices.end()) {
        t_id                    = ctx->add(target);
        vertices[target->name]  = t_id;
      } else
        t_id  = found->second;
      if (string key=source->name+"-->"+target->name; edges.find(key)==edges.end()) {
        edges[key]  = ctx->add(s_id,t_id,type);
      }
      if (source==item)
        ctx->_subjectId  = s_id;
      else if (target==item)
        ctx->_subjectId  = t_id;
    }
  }
  return ctx;
}

bool is_subdirectory_of(const fs::path &sub, const fs::path &parent) {
  return (*sub.lexically_relative(parent).begin()!=fs::path(".."));
}

GraphOwner Graph::pathContext(const Path &path) const {
  map<::doc::Name,Id,std::less<>>  vertices;
  auto title = (*--path.end()).string();
  if (title==".")
    title = (*--cli::srcRoot().end()).string();
  auto ctx = make_unique<Graph>(title);
  // populates new context with vertex inside «path»
  for(auto vid: this->vertices()) {
    auto &data = vertex(vid);
    if (is_subdirectory_of(Path(data.item->name),path))
      vertices[data.item->name]=ctx->add(data.item);
  }
  // add edges with both peer inside «path»
  for(auto eid: this->edges()) {
    auto [source, type, target] = link(eid);
    auto s_found = vertices.find(source->name)!=vertices.end();
    auto t_found = vertices.find(target->name)!=vertices.end();
    if (s_found && t_found)
      ctx->add(vertices[source->name],vertices[target->name],type);
  }
  return ctx;
}

auto Graph::edges(Id vertex_id) const -> IdSet {
  return _alist.edge_ids(vertex_id);
}

auto Graph::sourceId(Id edge_id) const -> Id {
  return _alist.edge_source_vertex_id(edge_id);
}

auto Graph::targetId(Id edge_id) const -> Id {
  return _alist.edge_target_vertex_id(edge_id);
}

const string &Graph::subject() const {
  return _subject;
}

auto Graph::subjectId() const -> Id {
  return _subjectId;
}

} // namespace doc
