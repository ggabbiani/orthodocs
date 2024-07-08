#pragma once

/*
 * Document graph header
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <commons/document.h>
#include <commons/varia/graph.h>

#include <memory>

namespace doc {

class Graph;
using GraphOwner  = std::unique_ptr<Graph>;

/**
 * language-domain: instance class generation
 * writer-domain  : instance serialization
 */
class Graph {
public:
  using VertexData    = Document::Vertex;
  using EdgeData      = Document::Edge;
  using AdjacencyList = varia::graph<VertexData,EdgeData>;
  using Id            = std::ptrdiff_t;
  using IdSet         = std::set<Id>;
  using Path          = std::filesystem::path;

  explicit Graph(const std::string &subject="");

  // add a vertex
  Id add(const VertexData::Item *item);
  IdSet vertices() const;
  // VertexData of the «i» vertex
  const VertexData &vertex(Id i) const;

  // ad an edge by its vertex (from->to) and type
  Id add(Id from, Id to, const EdgeData::Type &type);

  /**
   * returns all the edges ids
   */
  IdSet edges() const;
  /**
   * returns the edges ids having vertex_id as peer
   */
  IdSet edges(Id vertex_id) const;
  const EdgeData &edge(Id i) const;

  /*
   * returns the source vertex data
   */
  const VertexData &source(Id edge_id) const;

  /*
   * returns the source vertex id
   */
  Id sourceId(Id edge_id) const;

  /*
   * returns the target vertex data
   */
  const VertexData &target(Id edge_id) const;

  /*
   * returns the target vertex id
   */
  Id targetId(Id edge_id) const;

  /**
   * composite edge data retrieval
   */
  std::tuple<const VertexData::Item*,const EdgeData::Type&,const VertexData::Item*> link(Id edge_id) const;

  /**
   * creates a sub-graph with all and only the edges having
   * «item» as source or target.
   */
  GraphOwner vertexContext(const VertexData::Item *item) const;

  /**
   * creates a sub-graph with all and only the vertex located in «path»
   * NOTE: «path» must be absolute.
   */
  GraphOwner pathContext(const Path &path) const;

  /*
   * returns the graph semantic suggestion
   */
  const std::string &subject() const;

  /*
   * returns the graph semantic suggestion id
   */
  Id subjectId() const;

private:
  AdjacencyList _alist;
  std::string   _subject;
  Id            _subjectId  = -1;
};

}