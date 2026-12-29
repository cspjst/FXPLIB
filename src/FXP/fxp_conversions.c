/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include "fxp_conversions.h"
#include "fxp_limits.h"

fxp16_t fxp_fix_float(float f) {
    float scaled = f * (float)FXP_ONE;
    return (fxp16_t)(scaled >= 0.0f ? scaled + 0.5f : scaled - 0.5f);
}

/**
 * saturation arithmetic: a value outside fxp16_t is clamped to FXP_MAX or FXP_MIN, rather than wrapping
 */
fxp16_t fxp_saturate(int32_t n) {
    if (n > FXP_MAX) return (fxp16_t)FXP_MAX;
    if (n < FXP_MIN) return (fxp16_t)FXP_MIN;
    return (fxp16_t)n;
}
