/*
 * '<' and '>' used as comparison operators must never be lexed as an
 * include/use file path
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

c = a<b>c;
d = a < b > c;
e = (x<y) == (y>x);
if (a<b && c>d) cube();
function f(a,b) = a<b ? a : b>a ? b : a;
