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
 * Converts a 'file:' URI into a local path (percent-decoded, Windows drive
 * letters and UNC hosts managed); std::nullopt for any other scheme.
 */
std::optional<std::filesystem::path> uriToPath(std::string_view uri);

/**
 * Converts an absolute local path into a 'file:' URI.
 */
std::string pathToUri(const std::filesystem::path &path);

} // namespace lsp
