/*!
 * Multi-line string defaults must stay inside their indented code block.
 */

//! single line string
single = "one line";
//! string spanning more lines
multi = "first line
second line
  third line, indented";
//! line continuation
continued = "a long \
string";

//! module with a multi-line default
module m(text="top
bottom") {}

//! function with a multi-line default
function f(text="top
bottom") = text;
