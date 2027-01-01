#pragma once
/*
 * globals variables from cli.
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <commons/utils.h>

#include <spdlog/spdlog.h>
#include <filesystem>
#include <map>
#include <string>

  #ifdef BOOST_TEST_MODULE
  extern int main(int argc, char *argv[]);
  struct ut_custom_datadir;
  struct ut_fixture;
  #else
  extern int main(int argc, const char *argv[]);
  #endif

// the language server sets the source root from the workspace folder
namespace lsp { class Server; }

/**
 * Convenient namespace for command line passed program options.
 *
 * Actually defines the capability for main() function only to modify these
 * values during argument parsing (and for the language server to set the
 * source root from the workspace folder) while providing read-only access to
 * the rest of the world.
 */
namespace cli {

template <typename T> class Opt;
template <typename T> class Map;

namespace _impl {

template <typename T=bool>
class Base {
  #ifdef BOOST_TEST_MODULE
  friend int ::main(int argc, char *argv[]);
  friend struct ::ut_custom_datadir;
  friend struct ::ut_fixture;
  #else
  friend int ::main(int argc, const char *argv[]);
  #endif
  friend class ::lsp::Server;

  template <typename _T>
  friend class cli::Opt;
  template <typename _T>
  friend class cli::Map;

public:
  using Type = T;

  Base(const std::string &name, const std::string &desc)
  : name{name}, desc{desc} {}

  const std::string name;
  const std::string desc;

  /**
   * function operator acts as value getter
   */
  const Type& operator () () const {
    return value;
  }

private:
  mutable Type value;
};

} // namespace _impl

template <typename T>
struct Opt : public _impl::Base<T> {
  Opt(const std::string &name, const std::string &desc, T &&def={})
  : _impl::Base<T>{name,desc},defaultValue(std::move(def)) {
    this->value = defaultValue;
  }

  const T defaultValue;
};

template <typename T>
class Env : public Opt<T> {
public:
  Env(const std::string &name, const std::string &desc, const char *env)
  : Opt<T>{name,desc,Env::get(env)} {}
private:
  static T get(const char *env) {
    assert(env);
    const auto* val = getenv(env);
    return val ? T{val} : T{};
  }
};

using Flag = Opt<bool>;

class Version : public Opt<bool> {
  using Opt::Opt;

  /**
   * Version flag actually doesn't hold any value hence no getter
   */
  const Type& operator () () const = delete;
};

template <typename T>
struct Map : public _impl::Base<T> {
  using Super = _impl::Base<T>;
  using Key   = std::string;
  using M     = std::map<Key,T>;
  Map(const std::string &name, const std::string &desc, M &&m, const T &def={})
  : Super{name,desc},map(std::move(m)),defaultValue(value2key(def)) {
    this->value = map.at(defaultValue);
  }
  const M   map;
  // default value is in input (i.e Key) format
  const Key defaultValue;
private:
  // return the unique map key associated to «value»
  Key value2key(T value) {
    for(const auto& [k,v]: this->map)
      if (v==value)
        return k;
    throw std::domain_error("Unmapped value");
  }
};

/**
 * when true, admonitions emoji are enabled for the annotation.
 */
extern const Flag admonitions;
/**
 * data dir in canonical form in the following order of evaluation:
 *
 * * the value passed in the command line if any
 * * ${ODOX_DATADIR_ENV} if ODOX_DATADIR_ENV is set
 * * otherwise ODOX_INSTALL_FULL_DATADIR
 */
extern const Env<std::filesystem::path> dataDir;
/**
 * defines the annotation prologue string
 */
extern const Opt<std::string> decorations;
/**
 * document root in canonical form
 */
extern const Opt<std::filesystem::path> docRoot;
/**
 * source root in canonical form
 */
extern const Opt<std::filesystem::path> srcRoot;
/**
 * directories or files in any combination: paths can be passed either as
 * relative to «source root» or absolute.
 */
extern const Opt<FileSet> sources;
/**
 * when true, toc generation in document root is enabled
 */
extern const Flag toc;
/**
 * ignore this package prefix in the Table of Contents sort
 */
extern const Opt<std::vector<std::string>> ignorePrefix;
/**
 * if name matches any of the ignored prefixes then abbreviate
 */
extern std::string prefixAbbreviation(const std::string &name);
/**
 * how package dependencies are documented (default "text")
 * Possible values:
 *
 * - text (default)
 * - graph
 * - svg
 */
extern const Opt<std::string> pkg_deps;
/**
 * how the heading anchors of the generated Markdown are made:
 *
 * - github (default): no explicit id, the links use the slugs GitHub computes
 *   from the heading text;
 * - explicit: an explicit '{#id}' on every heading (mkdocs 'attr_list').
 */
extern const Opt<std::string> headingIds;
/**
 * set of directory for partial dependencies graphs
 */
extern const Opt<FileSet>     graphs;
/**
 * prefix used for private (i.e. not to be documented) IDs (variable,
 * function, module or whatever ...)
 */
extern const Opt<std::string> private_prefix;
/**
 * guess what ...
 */
extern const Version version;
/**
 * the build version: 'X.Y.Z' for a release build, 'X.Y.Z+N.gH[.dirty]' for a
 * development build (see docs/design/version-strings.md). Generated at every
 * build: only the sources including commons/version_commit.h see it directly.
 */
extern const char *buildVersion();
//! the commit of this build, see buildVersion()
extern const char *buildCommit();

using Verbosity = spdlog::level::level_enum;
/**
 * enables warnings
 */
extern const Map<Verbosity> verbosity;
/**
 * wether to follow orthodox annotation rules or not.
 */
extern const Flag orthodox;
/**
 * defines the language processor to be used.
 * For now only "scad" is supported.
 */
extern const Opt<std::string> language;
/**
 * defines the language processor to be used.
 * For now only "markdown" is supported.
 */
extern const Opt<std::string> writer;
/**
 * when true no progress info is shown
 */
extern const Flag noProgress;
} // namespace cli
