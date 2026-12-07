//! included library

include <deep.scad>

//! included constant
INC_K = 42;

/*!
 * Included function.
 */
function inc_f(
  //! first operand
  a,
  b=2
) = a+b;
