/*
 * bitwise operators (OpenSCAD 2026.11): | & << >> and unary ~
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

a = 6 | 1;
b = 6 & 3;
c = 1 << 4;
d = 256 >> 2;
e = ~5;
f = ~~5;
// precedence: comparison < | < & < shift < addition
g = 1 | 2 & 3 << 1 + 1;
h = (a | b) == 7 && c >> 1 < 10;
i = [ for (k=[0:3]) 1 << k ];
function mask(x,bits) = x & ((1 << bits) - 1);
module m(flags=15 & ~1) {}
