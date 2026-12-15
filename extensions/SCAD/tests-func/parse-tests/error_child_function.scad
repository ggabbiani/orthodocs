/*
 * error: no function definition in a module child, as in OpenSCAD
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

translate([1, 0, 0]) { function f() = 1; cube(); }
