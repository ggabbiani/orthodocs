/*
 * Unicode identifiers (OpenSCAD 2026.11, UAX #31 + '$' and '_' as starters)
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

lunghezza_α = 3;
größe = 2;
$spessore_β = 1;
_ñ = 0;
δ1 = lunghezza_α + größe;
名前 = "name";
function área(b,h) = b*h;
module cubo_ø(lato=lunghezza_α) cube(lato);
cubo_ø(área(δ1,2));
