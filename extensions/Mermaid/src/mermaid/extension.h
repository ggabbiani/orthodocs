#pragma once

/*
 * mermaid extension declaration
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// #include <scad/document.h>
#include <commons/extensions.h>

namespace mermaid {

class Extension : public graph::Extension {
public:
  static constexpr const char * const ID = "mermaid";

  static graph::Extension *builder(std::string_view id,const Dictionary &dict);
  explicit Extension(const Dictionary &dict);
  /**
   * Embedded document graph writing
   */
  std::string operator () (const GraphOwner &g, graph::Orientation orient) const override;
  void operator () (const GraphOwner &g, std::filesystem::path &out) const override;
};

} // namespace mermaid
