// SYNTAX TEST "source.scad" "OpenSCAD grammar"

include <lib/OFL/foundation/core.scad>
// <------- keyword.control.import.scad
//      ^ punctuation.definition.string.begin.scad
//       ^^^^^^^^^^^^^^^^^^^^^^^^^^^^ string.quoted.other.lt-gt.scad
use<x.scad>
// <--- keyword.control.import.scad

//! documentation line
// <--- comment.line.documentation.scad
// plain line
// <-------- comment.line.double-slash.scad
/*! documentation
    block */
// <-------- comment.block.documentation.scad
/* plain block */
// <------------- comment.block.scad

mask = 0xFF & ~(1 << 3) | 2 >> 1;
//     ^^^^ constant.numeric.hex.scad
//          ^ keyword.operator.bitwise.scad
//            ^ keyword.operator.bitwise.scad
//                ^^ keyword.operator.bitwise.scad
//                      ^ keyword.operator.bitwise.scad
//                          ^^ keyword.operator.bitwise.scad
r = a < b && c >= .5e-3 ? 1.0 : -2;
//    ^ keyword.operator.comparison.scad
//        ^^ keyword.operator.logical.scad
//             ^^ keyword.operator.comparison.scad
//                ^^^^^ constant.numeric.decimal.scad
//                      ^ keyword.operator.ternary.scad

s = "tab\t \x41 è \U01F600 end
//  ^ punctuation.definition.string.begin.scad
//      ^^ constant.character.escape.scad
//         ^^^^ constant.character.escape.scad
//                ^^^^^^^^ constant.character.escape.scad
//                        ^ - constant.character.escape.scad
continued";
// <--------- string.quoted.double.scad

$fn = 32;
// <--- variable.language.special.scad
ñandú = true;
//      ^^^^ constant.language.scad
x2 = undef;
//   ^^^^^ constant.language.scad

function $dollar(x) = x;
// <-------- storage.type.function.scad
//       ^^^^^^^ entity.name.function.scad
function città(x=PI) = len(x) + fl_bb(x);
//       ^^^^^ entity.name.function.scad
//               ^^ constant.language.scad
//                     ^^^ support.function.scad
//                              ^^^^^ entity.name.function.call.scad
f = function(x) x * 2;
//  ^^^^^^^^ storage.type.function.scad

module m(size=1) {
// <------ storage.type.module.scad
//     ^ entity.name.function.scad
  for (i = [0:2]) if (i>0) translate([i,0,0]) #cube(size);
//^^^ keyword.control.scad
//                ^^ keyword.control.scad
//                         ^^^^^^^^^ support.function.module.scad
//                                            ^ keyword.operator.modifier.scad
//                                             ^^^^ support.function.module.scad
  children();
//^^^^^^^^ support.function.module.scad
  intersection_for(i = [0:2]) rotate(i*30) cube(size);
//^^^^^^^^^^^^^^^^ support.function.module.scad
}
