// library found through --lib-path, outside the source root
include <common.scad>

//! a box from the library
module lib_box(
  //! edge length
  size
) {
  cube(size);
}

//! a function from the library
function lib_f(x) = x+lib_common();
