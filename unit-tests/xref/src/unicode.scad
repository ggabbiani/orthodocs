/*!
 * Unicode references: área(), cubo_ø{}, variable lunghezza_α, variable $spessore_β and 名前().
 *
 * Quoted references: «área()», “cubo_ø{}”, ‘名前()’, 「área()」 and (lunghezza_α ignored).
 *
 * ASCII after Unicode text: però plain() — perché plain() funziona.
 */

lunghezza_α = 3;
$spessore_β = 1;
function área(b,h) = b*h;
function 名前() = "name";
function plain() = 0;
module cubo_ø(lato=lunghezza_α) cube(lato);
