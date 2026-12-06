#pragma once
/*
 * Language Server Protocol base transport: Content-Length framed JSON-RPC messages
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <nlohmann/json.hpp>

#include <iosfwd>
#include <optional>

namespace lsp {

using json = nlohmann::json;

/**
 * Reads and writes LSP base protocol messages: a header part (at least
 * 'Content-Length: «bytes»') followed by an empty line and the JSON content.
 */
class Transport {
public:
  Transport(std::istream &in, std::ostream &out) : _in{in}, _out{out} {}

  /**
   * returns the next message or std::nullopt at end of input. Throws
   * std::runtime_error on malformed headers, json::parse_error on malformed
   * content.
   */
  std::optional<json> read();

  //! writes «message» and flushes the output
  void write(const json &message);

private:
  std::istream &_in;
  std::ostream &_out;
};

} // namespace lsp
