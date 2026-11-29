/*
 * 'each' inside list comprehensions: allowed after if/else/let/for clauses
 * and as a plain list element.
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// already supported
e = [ each [1,2] ];
f = [ for (i=[0:3]) each [i,i] ];
g = [ if (true) 1 ];
h = [ if (true) [1] else 2 ];
m = [ if (true) for (i=[0:1]) i ];

// 'each' after an if clause
a = [ if (true) each [1,2] ];
b = [ for (i=[0:3]) if (i>1) each [i,i] ];
c = [ 0, if (true) each [1,2], 3 ];

// 'each' in both branches of an if/else clause
d = [ if (true) each [1,2] else each [3] ];

// 'each' after a let clause
k = [ for (i=[0:3]) if (i>1) let(j=i) each [j] ];
