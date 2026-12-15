/*
 * statements and module children as OpenSCAD accepts them: blocks as
 * statements, 'use' at file level, 'for', 'let', 'assert', 'echo' and 'each'
 * as ordinary module ids, 'include' as a child, modifiers on any instantiation
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

use <includes.scad>

// a block as statement, at file level and nested, with any statement in it
{
  g = 1;
  function f(x) = x;
  module m() cube(g);
  { }
}
{ }
;

// the body of a module definition is any statement
module body_block(p) { { q = p; } echo(q); }
module body_assignment() x = 1;
module body_definition() function h() = 1;
module body_instantiation() cube();

// children: ';', an instantiation, a block of children and assignments
translate([1, 0, 0]);
translate([1, 0, 0]) rotate(45) cube();
translate([1, 0, 0]) { t = 2; cube(t); { s = t; sphere(s); } ; }
translate([1, 0, 0]) include <includes.scad>
translate([1, 0, 0]) { include <includes.scad> }

// if/else branches are children
if (g) cube(); else { e = 1; sphere(e); }
if (g) if (g) cube(); else sphere();

// module ids that are keywords, with any argument
for (i = [0:1]) let (k = i) cube(k);
for ([0:1]) cube();
let (1) cube();
assert(true, "message", 3) cube();
echo(a = 1, 2) cube();
each(1) cube();
let (a = 1) if (a) cube();

// modifiers on any instantiation, children included
#if (g) cube();
*for (i = [0:1]) cube();
translate([1, 0, 0]) !%cube();
