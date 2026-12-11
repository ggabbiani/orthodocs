/*
 * as in OpenSCAD: list comprehensions as vector elements, vectors and ranges, module instantiations with their child
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

a = [let(x = 1) x];                       // 'let' expression as element
b = [let(x = 2) for (i = [0 : x]) i];     // 'let' list comprehension
c = [(for (i = [0 : 2]) i)];              // parenthesized list comprehension
d = [for (i = [0 : 2]) i, 3, each [4, 5]];
e = [if (true) 1 else 2, if (false) 3];
f = [for (i = 0; i < 3; i = i + 1) i];    // C-style
g = [[1, 2], [3 : 4], [5 : 1 : 7]];
h = [];
k = [1, 2, ];                             // trailing comma

translate([1, 0, 0]) rotate(45) cube(1);  // chain: each instance is the child of the previous one
union() { sphere(1); cube(1); }
echo(a);
assert(true) cube(1);
