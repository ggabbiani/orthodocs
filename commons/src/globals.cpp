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
#include <commons/error_info.h>
#include <commons/globals.h>

#include <cstdlib>

using namespace std;
namespace fs=std::filesystem;

namespace cli {

const Flag noProgress{
  // description
  "when true no progress info is shown",
  // defaults
  false
};

const Flag admonitions{
  // description
  "when enabled any admonition found in annotations will be enriched with a"
  " corresponding emoji"
};

const Env<fs::path> dataDir{
  // description
  "path to data directory, when not passed is retrieved from the environment"
  " variable '" ODOX_DATADIR_ENV "'",
  // environment variable name
  ODOX_DATADIR_ENV
};

const Opt<std::string> decorations{
  // description
  "prefix used inside comments to distinguish a simple comment from an annotation."
  " Set to '' means no decorations, and all the comments are interpreted as"
  " annotations.",
  // default
  "!"
};

const Opt<fs::path> docRoot{
  // description
  "document tree root - either an absolute or current directory relative path"
};

const Opt<fs::path> srcRoot{
  // description
  "source tree root - either an absolute or current directory relative path"
};

const Opt<FileSet> sources{
  // description
  "«source root» sub-trees and/or files - either as absolute or «source root»"
  " relative path. If missing all the «source root» content sources will be"
  " scanned"
};

const Flag toc{
  // description
  "generate a Table of Contents in the document tree root"
};

const Opt<vector<string>> ignorePrefix{
  // description
  "ignore this package prefix in the Table of Contents sort"
};

const Opt<string> graphType{
  // description
  "set package dependencies representation by text list or by a dependency graph"
  " (default TEXT)",
  // default
  "text"
};

const Opt<FileSet> graphs{
  // description
  "list of root relative directories where placing graphs"
};

const Opt<std::string> private_prefix{
  // description
  "prefix used for private (not to be documented) IDs (variable, function, module"
  " or whatever)",
  // defaults
  "__"
};

const Version version{
  // description
  "orthodocs version " ODOX_VERSION_STR " commit " ODOX_VERSION_COMMIT
};

const Map<Verbosity> verbosity{
  // description
  "set spdlog verbosity",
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
  // description
  "comments for parameters are preceding their formal definition",
  // defaults
  true
};

const Opt<std::string> language{
  // description
  "<no description either>",
  // defaults
  "scad"
};

const Opt<std::string> writer{
  // description
  "<no description either>",
  // defaults
  "markdown"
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

namespace validator {

string srcRootRelative(string &sub) {
  if (srcRoot().empty())
    return "«source tree root» unset";
  if (fs::path(sub).is_absolute())
    sub = fs::relative(sub,cli::srcRoot()).make_preferred().generic_string();
  cwd cd(cli::srcRoot());
  if (!fs::exists(sub))
    return "«"+sub+"» not existing";
  return "";
}

string existingCanonicalDir(string &dir) {
  fs::path p(dir);
  return !fs::exists(p) ? "Directory does not exist: " + dir : canonicalDir(dir);
}

string canonicalDir(string &dir) {
  try {
    fs::path p(dir);
    if (!fs::exists(p))
      fs::create_directories(p);
    if (!fs::is_directory(p))
      return  "If existing, must be a directory: " + dir;
    dir = fs::canonical(p).string();
    return string();
  } catch(const fs::filesystem_error &error) {
    return error.what();
  } catch(...) {
    throw_with_nested(runtime_error(ERR_CALL("\""+dir+"\"")));
  }
}

} // namespace validator

} // namespace cli

