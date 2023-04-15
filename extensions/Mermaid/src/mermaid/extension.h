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
  // using Annotation  = ::doc::Annotation;
  // using Dictionary  = ::doc::xref::Dictionary;
  // using Function    = scad::doc::Function;
  // using Item        = ::doc::Item;
  // using Module      = scad::doc::Module;
  // using Package     = scad::doc::Package;
  // using Parameter   = ::doc::Parameter;
  // using SubToC      = ::doc::SubToC;
  // using ToC         = ::doc::ToC;
  // using Variable    = scad::doc::Variable;

  static constexpr const char * const ID = "mermaid";

  static graph::Extension *builder(std::string_view id,Dictionary &dict);
  Extension(Dictionary &dict);

private:
};

} // namespace mermaid
