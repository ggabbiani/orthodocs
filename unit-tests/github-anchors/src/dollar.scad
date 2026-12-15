/*!
 * GitHub anchors: '$', case and duplicates in the same page.
 *
 * ### variable x
 *
 * The heading above is a heading of the page too: GitHub gives it the
 * 'variable-x' slug, so the items below get the next suffixes.
 *
 * ```
 * # not a heading, inside a code block
 * ```
 *
 * See variable $x, variable x, variable X, variable $X, variable _y_.
 */

//! special variable $x
$x = 1;
//! variable x
x = 2;
//! variable X
X = 3;
//! special variable $X
$X = 4;
//! a name GitHub would render as emphasis
_y_ = 5;

//! function $f: see $f() and f()
function $f() = 1;
//! function f
function f() = 2;

//! module f: see f{} and F{}
module f() {}
//! module F
module F() {}
