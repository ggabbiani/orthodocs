/*
 * global variables definition
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <commons/config.h>
#include <commons/globals.h>
#include <commons/version_commit.h>

#include <cstdlib>

using namespace std;
namespace fs=std::filesystem;

namespace cli {

const Flag noProgress{
  // name
  "--no-progress",
  // description
  "do not show the progress bars: they are shown only when the output is a"
  " terminal, and never with '--verbosity off'",
  // defaults
  false
};

const Flag admonitions{
  // name
  "-a,--admonitions",
  // description
  "enrich the admonitions found in the annotations with the corresponding emoji"
};

const Env<fs::path> dataDir{
  // name
  "--data-dir",
  // description
  "data directory (the SPDX license lists): when missing, it is taken from the"
  " environment variable '" ODOX_DATADIR_ENV "', set by the 'orthodocs' wrapper."
  " Touch only if you know what you do",
  // environment variable name
  ODOX_DATADIR_ENV
};

const Opt<std::string> decorations{
  // name
  "--decorations",
  // description
  "prefix marking a comment as an annotation, i.e. '!' in '//!' and '/*!'. When"
  " empty (''), every comment is an annotation, the decorated ones ('//!',"
  " '///', '/*!', '/**') read without their decoration",
  // default
  "!"
};

const Opt<fs::path> docRoot{
  // name
  "-d,--doc-root",
  // description
  "document tree root, absolute or relative to the current directory: created"
  " when missing"
};

const Opt<fs::path> srcRoot{
  // name
  "-s,--src-root",
  // description
  "source tree root, an existing directory, absolute or relative to the current"
  " directory"
};

const Opt<FileSet> sources{
  // name
  "sources",
  // description
  "files and sub-trees of the source tree to document, absolute or relative to"
  " the source tree root. When missing, every source under the source tree root"
  " is documented"
};

const Flag toc{
  // name
  "-t,--toc",
  // description
  "generate a Table of Contents (toc.md) in the document tree root"
};

const Opt<vector<string>> ignorePrefix{
  // name
  "-i,--ignore-prefix",
  // description
  "package name prefix ignored when sorting the Table of Contents (repeatable)"
};

string prefixAbbreviation(const string &name) {
  string  abbreviated = name;
  for(const auto &pfx: ignorePrefix()) {
    auto    len = pfx.length();
    if (nocase::equal(name.substr(0,len),pfx)) {
      abbreviated = name.substr(len);
      break;
    }
  }
  return abbreviated;
}

const Opt<string> pkg_deps{
  // name
  "--pd,--pkg-deps",
  // description
  "package dependencies representation: 'text' (a list of the included and used"
  " packages) or 'graph' (a Mermaid graph). 'svg' is accepted and gives the list",
  // default
  "text"
};

const Opt<string> headingIds{
  // name
  "--heading-ids",
  // description
  "heading anchors: 'github' (the default) for the GitHub Markdown renderer,"
  " where links use the anchors GitHub computes from the heading text;"
  " 'explicit' for mkdocs with its 'attr_list' extension, where every heading"
  " carries an explicit '{#id}'",
  // default
  "github"
};

const Opt<FileSet> graphs{
  // name
  "-g,--graphs",
  // description
  "directories of the source tree, relative to its root, where a dependency graph"
  " of their packages is written"
};

const Opt<std::string> private_prefix{
  // name
  "-p,--private",
  // descritption
  "prefix of the private names (variables, functions and modules), left out of"
  " the documentation",
  // defaults
  "__"
};

const Version version{
  // name
  "-v,--version",
  // description
  "orthodocs version " ODOX_BUILD_VERSION " commit " ODOX_VERSION_COMMIT
};

const char *buildVersion() {
  return ODOX_BUILD_VERSION;
}

const char *buildCommit() {
  return ODOX_VERSION_COMMIT;
}

const Map<Verbosity> verbosity{
  // name
  "-V,--verbosity",
  // description
  "message verbosity: trace, debug, info, warn, error, critical or off",
  // map
  {
    {"trace",     Verbosity::trace    },
    {"debug",     Verbosity::debug    },
    {"info",      Verbosity::info     },
    {"warn",      Verbosity::warn     },
    {"error",     Verbosity::err      },
    {"critical",  Verbosity::critical },
    {"off",       Verbosity::off      }
  },
  // defaults
  Verbosity::err
};

const Flag orthodox{
  // name
  "-o,--orthodox,!--unorthodox",
  // description
  "parameter annotations precede the parameter (--orthodox, the default) or follow"
  " it (--unorthodox)",
  // defaults
  true
};

const Opt<std::string> language{
  // name
  "<no name yet>",
  // description
  "<no description either>",
  // defaults
  "scad"
};

const Opt<std::string> writer{
  // name
  "<no name yet>",
  // description
  "<no description either>",
  // defaults
  "markdown"
};

}
