#pragma once
/*
 * Progress indicator bar.
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <commons/globals.h>

#include <spdlog/spdlog.h>

#include <indicators/block_progress_bar.hpp>
#include <indicators/cursor_control.hpp>

#include <cstdio>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

template <class T>
class Bar {
public:
  Bar(const T &container,const char *type,size_t width=50)
  : _bar{
      indicators::option::BarWidth{width},
      indicators::option::ShowPercentage{true},
      indicators::option::MaxProgress{container.size()},
      indicators::option::ForegroundColor{indicators::Color::green}
    },
    _end{"✔ "+std::to_string(std::size(container))+" "+type},
    _enabled{enabled()}
  {
    if (_enabled)
      indicators::show_console_cursor(false);
  }
  Bar(const Bar&) = delete;
  Bar(const Bar&&) = delete;
  Bar & operator = (const Bar &) = delete;
  Bar & operator = (Bar &&) = delete;
  // set text as postfix
  void status([[maybe_unused]] const std::string_view &text) {
    if (_enabled) {
      _bar.set_option(indicators::option::PostfixText{text});
      _bar.print_progress();
    }
  }
  // update progress bar
  void operator ++(int) {
    if (_enabled)
      _bar.tick();
  }
  ~Bar() {
    if (!_enabled)
      return;
    try {
      if (!std::uncaught_exceptions()) {
        status(_end);
        _bar.mark_as_completed();
      }
    } catch(...) {
      // never throw from a destructor: the cursor is restored anyway below
    }
    indicators::show_console_cursor(true);
  }

private:
  // progress is shown only on a terminal, unless --no-progress or --verbosity off
  static bool enabled() {
    return !cli::noProgress() && cli::verbosity()!=cli::Verbosity::off && isTerminal();
  }
  static bool isTerminal() {
#ifdef _WIN32
    return _isatty(_fileno(stdout));
#else
    return isatty(fileno(stdout));
#endif
  }
  indicators::BlockProgressBar        _bar;
  std::string                         _end;
  const bool                          _enabled;
};
