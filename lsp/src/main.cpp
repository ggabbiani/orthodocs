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

#include <CLI/CLI.hpp>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <cstdlib>
#include <filesystem>
#include <iostream>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif  // defined(_WIN32)

using namespace std;

namespace fs=std::filesystem;

int main(int argc, const char *argv[]) {
  CLI::App app{"OrthoDocs language server: speaks LSP over stdin/stdout.","orthodocs-lsp"};

  // stdout is reserved to the protocol: every log goes to stderr
  spdlog::set_default_logger(spdlog::stderr_color_mt("orthodocs-lsp"));
  spdlog::set_pattern("%^[%l]%$ %v");

  // same options as the orthodocs command line
  app.add_option(cli::srcRoot.name, cli::srcRoot.value, "source tree root, usually the workspace folder (default: current directory)")
    ->check(CLI::ExistingDirectory);
  app.add_option(cli::decorations.name, cli::decorations.value, cli::decorations.desc)
    ->default_val(cli::decorations.defaultValue);
  app.add_option(cli::private_prefix.name, cli::private_prefix.value, cli::private_prefix.desc)
    ->default_val(cli::private_prefix.defaultValue);
  app.add_flag(cli::orthodox.name, cli::orthodox.value, cli::orthodox.desc)
    ->default_val(cli::orthodox.defaultValue);
  app.add_option(cli::verbosity.name,cli::verbosity.value,cli::verbosity.desc)
    ->transform(CLI::CheckedTransformer(cli::verbosity.map))
    ->default_val(cli::verbosity.defaultValue);
  app.set_version_flag(cli::version.name, "orthodocs-lsp version " ODOX_VERSION_STR " commit " ODOX_VERSION_COMMIT);

  try {
    app.parse(argc, argv);
  } catch (const CLI::Error &error) {
    return app.exit(error);
  }

  try {
    cli::srcRoot.value = fs::canonical(cli::srcRoot().empty() ? fs::current_path() : cli::srcRoot());
    spdlog::set_level(cli::verbosity());

#if defined(_WIN32)
    // no CR/LF translation: Content-Length counts the exact bytes
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif  // defined(_WIN32)

    ios::sync_with_stdio(false);
    lsp::Transport  transport(cin,cout);
    lsp::Server     server(transport);
    return server.run();
  } catch(const exception &e) {
    spdlog::critical("{}",e.what());
    return EXIT_FAILURE;
  }
}
