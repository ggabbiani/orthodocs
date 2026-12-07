#pragma once
/*
 * conversions between the OrthoDocs model and the LSP conventions
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace lsp {

/**
 * Returns the 0-based «line» of «text» (lines end with '\n', as for ANTLR),
 * without its line terminator; an empty view past the last line.
 */
std::string_view line(std::string_view text, std::size_t line);

/**
 * Converts a column in Unicode code points into UTF-16 code units, the LSP
 * default position encoding: characters outside the BMP count 2. Columns past
 * the end of «line» are clamped to its end.
 */
std::size_t utf16Column(std::string_view line, std::size_t codepoints);

/**
 * Converts a column in UTF-16 code units into a byte offset in «line» (clamped
 * to its end).
 */
std::size_t byteOffset(std::string_view line, std::size_t utf16);

/**
 * Converts a byte offset in «line» into UTF-16 code units.
 */
std::size_t utf16Offset(std::string_view line, std::size_t bytes);

/**
 * Converts a byte offset in «line» into Unicode code points.
 */
std::size_t codePointOffset(std::string_view line, std::size_t bytes);

/**
 * An identifier found in a line: [begin,end) byte offsets.
 */
struct Identifier {
  std::size_t begin;
  std::size_t end;
};

/**
 * Returns the identifier containing (or ending at) byte offset «at» of «line»,
 * with the same characters recognized by the cross-references: ASCII letters,
 * digits and '_', non-ASCII letters, an optional leading '$'.
 */
std::optional<Identifier> identifierAt(std::string_view line, std::size_t at);

/**
 * Converts a 'file:' URI into a local path (percent-decoded, Windows drive
 * letters and UNC hosts managed); std::nullopt for any other scheme.
 */
std::optional<std::filesystem::path> uriToPath(std::string_view uri);

/**
 * Converts an absolute local path into a 'file:' URI.
 */
std::string pathToUri(const std::filesystem::path &path);

} // namespace lsp
