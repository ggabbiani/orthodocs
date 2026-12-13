/*
 * intersection_for() is a built-in module, not a keyword: the OpenSCAD parser
 * accepts every module instantiation form for it, and its name as any other
 * identifier
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// named argument
intersection_for(n = [1 : 6]) rotate([0, 0, n * 60]) translate([5, 0, 0]) sphere(r = 12);

// positional argument
intersection_for([0 : 2]) cube(1);

// more arguments, then a block
intersection_for(i = [0 : 2], j = [1]) {
  cube(i + j);
}

// as a variable and as a user module, hiding the built-in
intersection_for = 1;
module intersection_for(i) {
  children();
}
