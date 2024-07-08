/*
 * mermaid extension definition
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "extension.h"

using namespace std;

namespace fs=std::filesystem;
namespace xref=::doc::xref;

namespace mermaid {

Extension::Extension(const Dictionary &dict)
  : graph::Extension(ID,dict) {
  spdlog::trace("mermaid extension loaded");
}

graph::Extension *Extension::builder(string_view id,const Dictionary &dict) {
  return (id==ID) ? &Singleton<Extension>::instance(dict) : nullptr;
}

string Extension::operator () (const GraphOwner &g, graph::Orientation orientation) const {
  static const array<string,4> available{"TB","BT","RL","LR"};

  map<Graph::Id,bool> edge_is_described;
  stringstream out;

  out << "graph " << available[to_underlying(orientation)] << endl;
  // node definitions
  for(auto vid: g->vertices()) {
    auto &data = g->vertex(vid);
    out << string(4,' ') << 'V' << vid << '('+data.item->name+')' << endl;
  }
  // edge definitions
  for(auto vid: g->vertices()) {
    spdlog::trace("Vertex '{}':",g->vertex(vid).item->name);
    for(auto eid: g->edges(vid)) {
      auto [src, type, tgt] = g->link(eid);
      auto src_id  = g->sourceId(eid);
      auto tgt_id  = g->targetId(eid);
      if (!edge_is_described[eid])
        out << string(4,' ') << 'V' << src_id << " --o|" << type << "| V" << tgt_id << endl;
      edge_is_described[eid]  = true;
    }
  }
  // define a different style for subject id if any
  if (g->subjectId()!=-1)
    out << "style V" << g->subjectId() << " stroke-width:4px,stroke:#000" << endl;
  return out.str();
}

void Extension::operator () (const GraphOwner &g, std::filesystem::path &out) const {
  spdlog::warn("***{} NOT IMPLEMENTED YET***",__PRETTY_FUNCTION__);
}

} // namespace mermaid

extern "C" {

graph::Extension::Builder mermaid_builder = mermaid::Extension::builder;

}
