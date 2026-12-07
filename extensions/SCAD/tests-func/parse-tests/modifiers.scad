/*
 * modifiers: single and stacked, as OpenSCAD accepts them
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

%cube(1);
#cube(1);
!cube(1);
*cube(1);

// stacked (i.e. NopSCADlib vitamins/blower.scad)
*%square([2, 1]);
#!%cube(1);
* # translate([1, 0, 0]) cube(1);

module m() {
  %#children();
}
