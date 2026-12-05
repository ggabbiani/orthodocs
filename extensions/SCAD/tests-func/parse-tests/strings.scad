/*
 * string literals: multi-line, line continuation and escape sequences
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// escape sequences already supported
a = "tab\t newline\n quote\" backslash\\ unicodeè";
// \x and \U escapes
b = "\x41\x7f";
c = "\U01F600";
// string spanning more than one line
d = "first line
second line";
// backslash + new line: line continuation (2026.11)
e = "a long \
string";
// undefined escape sequence: warning in OpenSCAD 2026.11, not an error
f = "\q";
