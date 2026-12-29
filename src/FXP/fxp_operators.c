/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "fxp_operators.h"

#include <errno.h>

// the root of a non-negative x (fxp_isqrt.asm)
fxp16_t fxp_isqrt(fxp16_t x);
// "*" undecorated name for .asm; x in AX
#pragma aux fxp_isqrt "*" parm [ax] value [ax] modify exact [ax bx cx dx];

/**
 * a negative x has no real root: rather than trap (DOSFXP raised INT 0), set errno to EDOM and return 0
 */
fxp16_t fxp_sqrt(fxp16_t x) {
    if (x < 0) {
        errno = EDOM;
        return 0;
    }
    return fxp_isqrt(x);
}
