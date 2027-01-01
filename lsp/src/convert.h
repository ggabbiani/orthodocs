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
#include <functional>
#include <optional>
#include <string>
#include <set>
#include <string_view>
#include <vector>

namespace lsp {

/**
 * Returns the 0-based «line» of «text» (lines end with '\n', as for ANTLR),
 * without its line terminator; an empty view past the last line.
 */
std::string_view line(std::string_view text, std::size_t line);

/**
 * Returns all the lines of «text», split once, with the same rules of line():
 * use it when many positions of the same text are converted.
 */
std::vector<std::string_view> lines(std::string_view text);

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
 * Returns the path (without angle brackets) of the 'include <path>' or
 * 'use <path>' of «line» whose '<path>' contains (or ends at) byte offset
 * «at». Only the text is read, so it works while the document has syntax
 * errors; the keyword and the path must be on the same line.
 */
std::optional<Identifier> filePathAt(std::string_view line, std::size_t at);

/**
 * What can be written at a position of a source, see completionAt().
 */
struct Completion {
  enum class Context {
    none,       //!< nothing to suggest: comment, string, file path, number, member, new name
    statement,  //!< a statement, or the child of a module
    expression  //!< a value
  };
  /**
   * the call an argument of which starts at the position
   */
  struct Call {
    //! the called function or module
    std::string           name;
    bool                  function;
    //! positional arguments before the position
    std::size_t           positional;
    //! the other named arguments, the ones after the position included
    std::set<std::string> named;
    //! the name at the position is already followed by '='
    bool                  assigned;
  };
  Context             context;
  //! byte offset of the name being written (the position itself when none)
  std::size_t         begin;
  //! where a named argument can be written
  std::optional<Call> call;
  /**
   * the 'include' or 'use' path the position is in, up to its end: '>' when
   * «closed», the position itself otherwise. The context is none.
   */
  struct Path {
    std::size_t begin;
    std::size_t end;
    bool        closed;
  };
  std::optional<Path> path;
};

/**
 * Returns what can be written at byte offset «at» of «text». Only the text
 * is read, with no parse: while typing it has nearly always a syntax error.
 * What follows the position matters only for the arguments of Call.
 */
Completion completionAt(std::string_view text, std::size_t at);

/**
 * Returns the names of «text», keywords included, overlapping the bytes
 * [begin,end): comments, strings, file paths, numbers and the name containing
 * (or ending at) «except» are left out.
 */
std::set<std::string_view> namesIn(std::string_view text, std::size_t begin, std::size_t end, std::size_t except);

/**
 * The bytes changed between two versions of a text: [begin,before) in the old
 * one is [begin,after) in the new one.
 */
struct Change {
  std::size_t begin;
  std::size_t before;
  std::size_t after;
  //! the offset in the old text of «offset» of the new one: the start of the
  //! change when inside it
  std::size_t old(std::size_t offset) const;
};
Change changed(std::string_view before, std::string_view after);

/**
 * Converts a 'file:' URI into a local path (percent-decoded, Windows drive
 * letters and UNC hosts managed); std::nullopt for any other scheme.
 */
std::optional<std::filesystem::path> uriToPath(std::string_view uri);

/**
 * Converts an absolute local path into a 'file:' URI.
 */
std::string pathToUri(const std::filesystem::path &path);

/**
 * the cross-references recognized in the annotations, as for the generated
 * documentation: 'name()', 'name{}' and 'variable name'
 */
enum class XrefKind {function, module, variable};

/**
 * returns the link target of a cross-reference, std::nullopt when not resolved
 */
using XrefResolver = std::function<std::optional<std::string>(XrefKind kind, const std::string &name)>;

/**
 * Returns the Markdown «text» with its cross-references turned into links to
 * the targets returned by «resolve» (left as they are when not resolved). Code
 * spans, fenced and indented code blocks and existing links are untouched.
 */
std::string linkXrefs(std::string_view text, const XrefResolver &resolve);

/**
 * returns the URI of the image at a relative path (percent-decoded),
 * std::nullopt when not found
 */
using ImageResolver = std::function<std::optional<std::string>(const std::filesystem::path &relative)>;

/**
 * Returns the Markdown «text» with the relative destinations of its images
 * ('![alt](path)', 'path' neither absolute nor a URI) replaced with the URIs
 * returned by «resolve» (left as they are when not resolved). Code spans,
 * fenced and indented code blocks are untouched.
 */
std::string linkImages(std::string_view text, const ImageResolver &resolve);

/**
 * a semantic token: 0-based line, column and length in UTF-16 code units,
 * indexes in the legend of the token types and bit set of the modifiers
 */
struct SemanticToken {
  std::size_t line;
  std::size_t column;
  std::size_t length;
  unsigned    type;
  unsigned    modifiers;
};

/**
 * Encodes «tokens» as the 'data' of a textDocument/semanticTokens response:
 * five integers per token, line and column relative to the previous one.
 * Tokens are sorted by position, the ones starting where another one already
 * starts are dropped.
 */
std::vector<unsigned> encode(std::vector<SemanticToken> tokens);

} // namespace lsp
