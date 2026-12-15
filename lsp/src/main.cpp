/*
 * orthodocs-lsp: OrthoDocs language server over stdin/stdout
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "server.h"
#include "transport.h"

#include <commons/config.h>
#include <commons/globals.h>
#include <commons/version_commit.h>

#include <CLI/CLI.hpp>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif  // defined(_WIN32)

using namespace std;

namespace fs=std::filesystem;

namespace {

/*
 * the directories searched for include/use, after the including file
 * directory, in the OpenSCAD order: «explicit» (--lib-path), OPENSCADPATH,
 * the user library directory and the libraries installed with OpenSCAD.
 * Only existing directories, each once.
 */
vector<fs::path> libraryPaths(const vector<string> &explicitPaths) {
  vector<fs::path> candidates(explicitPaths.begin(),explicitPaths.end());
#if defined(_WIN32)
  const char separator = ';';
#else
  const char separator = ':';
#endif
  if (const char *env = getenv("OPENSCADPATH")) {
    string_view value(env);
    for (size_t begin=0; begin<=value.size();) {
      auto end = value.find(separator,begin);
      if (end==string_view::npos)
        end = value.size();
      if (end>begin)
        candidates.emplace_back(value.substr(begin,end-begin));
      begin = end+1;
    }
  }
#if defined(_WIN32)
  if (const char *profile = getenv("USERPROFILE"))
    candidates.push_back(fs::path(profile)/"Documents"/"OpenSCAD"/"libraries");
  if (const char *programs = getenv("PROGRAMFILES"))
    candidates.push_back(fs::path(programs)/"OpenSCAD"/"libraries");
#elif defined(__APPLE__)
  if (const char *home = getenv("HOME"))
    candidates.push_back(fs::path(home)/"Documents"/"OpenSCAD"/"libraries");
  candidates.emplace_back("/Applications/OpenSCAD.app/Contents/Resources/libraries");
#else
  if (const char *data = getenv("XDG_DATA_HOME"); data && *data)
    candidates.push_back(fs::path(data)/"OpenSCAD"/"libraries");
  else if (const char *home = getenv("HOME"))
    candidates.push_back(fs::path(home)/".local"/"share"/"OpenSCAD"/"libraries");
  candidates.emplace_back("/usr/local/share/openscad/libraries");
  candidates.emplace_back("/usr/share/openscad/libraries");
#endif
  vector<fs::path> result;
  for (const auto &candidate: candidates) {
    error_code error;
    auto directory = fs::canonical(candidate,error);
    if (!error && fs::is_directory(directory,error) && find(result.begin(),result.end(),directory)==result.end())
      result.push_back(directory);
  }
  return result;
}

} // namespace

int main(int argc, const char *argv[]) {
  CLI::App app{"OrthoDocs language server: speaks LSP over stdin/stdout.","orthodocs-lsp"};

  // stdout is reserved to the protocol: every log goes to stderr
  spdlog::set_default_logger(spdlog::stderr_color_mt("orthodocs-lsp"));
  spdlog::set_pattern("%^[%l]%$ %v");

  // same options as the orthodocs command line
  app.add_option(cli::srcRoot.name, cli::srcRoot.value, "source tree root, as for orthodocs (default: the workspace folder received from the editor)")
    ->check(CLI::ExistingDirectory);
  app.add_option(cli::docRoot.name, cli::docRoot.value, "document tree root, as for orthodocs: the relative image paths of the annotations are resolved from the pages generated there (no images in the hover when missing)")
    ->check(CLI::ExistingDirectory);
  app.add_option(cli::decorations.name, cli::decorations.value, cli::decorations.desc)
    ->default_val(cli::decorations.defaultValue);
  app.add_option(cli::private_prefix.name, cli::private_prefix.value, cli::private_prefix.desc)
    ->default_val(cli::private_prefix.defaultValue);
  // flags take their default from cli:: (no '[1]' in the help)
  app.add_flag(cli::orthodox.name, cli::orthodox.value, cli::orthodox.desc);
  // the levels are listed by the description: no validator text in the help
  app.add_option(cli::verbosity.name,cli::verbosity.value,string(cli::verbosity.desc)+". The messages go to stderr, stdout being reserved to the protocol")
    ->transform(CLI::CheckedTransformer(cli::verbosity.map).description(""))
    ->type_name("LEVEL")
    ->default_val(cli::verbosity.defaultValue);
  vector<string> libPaths;
  app.add_option("--lib-path",libPaths,"library directory searched for the include/use files, before OPENSCADPATH and the OpenSCAD library directories (repeatable)");
  string builtins;
  // tests only: not in the help
  app.add_option("--builtins",builtins,"OpenSCAD built-ins file read in place of the compiled in one (tests)")
    ->check(CLI::ExistingFile)
    ->group("");
  app.set_version_flag(cli::version.name, "orthodocs-lsp version " ODOX_BUILD_VERSION " commit " ODOX_VERSION_COMMIT);

  try {
    app.parse(argc, argv);
  } catch (const CLI::Error &error) {
    return app.exit(error);
  }

  try {
    // without --src-root, set by 'initialize' from the workspace folder
    if (!cli::srcRoot().empty())
      cli::srcRoot.value = fs::canonical(cli::srcRoot());
    if (!cli::docRoot().empty())
      cli::docRoot.value = fs::canonical(cli::docRoot());
    spdlog::set_level(cli::verbosity());

#if defined(_WIN32)
    // no CR/LF translation: Content-Length counts the exact bytes
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif  // defined(_WIN32)

    ios::sync_with_stdio(false);
    lsp::Transport  transport(cin,cout);
    auto            libraries = libraryPaths(libPaths);
    for (const auto &directory: libraries)
      spdlog::info("library path: {}",directory.string());
    lsp::Server     server(transport,libraries,builtins.empty() ? optional<fs::path>{} : fs::path(builtins));
    return server.run();
  } catch(const exception &e) {
    spdlog::critical("{}",e.what());
    return EXIT_FAILURE;
  }
}
