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

Extension::Extension(Dictionary &dict)
  : graph::Extension(ID,dict) {
}

graph::Extension *Extension::builder(string_view id,Dictionary &dict) {
  return (id==ID) ? &Singleton<Extension>::instance(dict) : nullptr;
}

} // namespace mermaid

extern "C" {

graph::Extension::Builder mermaid_builder = mermaid::Extension::builder;

}
