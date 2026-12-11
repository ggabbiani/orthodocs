/*
 * error: a list comprehension can't start a range, as in OpenSCAD
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

x = [for (i = [0 : 2]) i : 3];
