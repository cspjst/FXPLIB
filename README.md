```
███████╗██╗  ██╗██████╗ ██╗     ██╗██████╗
██╔════╝╚██╗██╔╝██╔══██╗██║     ██║██╔══██╗
█████╗   ╚███╔╝ ██████╔╝██║     ██║██████╔╝
██╔══╝   ██╔██╗ ██╔═══╝ ██║     ██║██╔══██╗
██║     ██╔╝ ██╗██║     ███████╗██║██████╔╝
╚═╝     ╚═╝  ╚═╝╚═╝     ╚══════╝╚═╝╚═════╝
 © Jeremy Simon Thornton 2026 v 0.1.0
```
# FXPLIB
C99/8086 library for 16-bit 10:6 fixed-point maths: saturating arithmetic, square root and BAM8 trigonometry.

Part of RETROLIB: C99 and 8086 assembly for the 16-bit IBM PC, XT, AT and clones, built with Open Watcom (large model).

> [!NOTE]
> I write my own code and use Claude for code review, test harnesses and planning; it writes library code only when I ask.
>
> How I work with Claude, and what it may do here: [claude/claude-agreement.md](claude/claude-agreement.md)

## The format

`fxp16_t` is a signed 10:6 fixed-point value in an `int16_t`: -512.0 to +511.984375 in steps of 1/64. Ten integer bits cover the widest display of the 8088 era (HGA's 720 pixels) as one plane, Y up, with the origin at the centre, so positions stay the same whatever the display mode. Six fractional bits give pi as 201/64, 0.031% off. The format is from [DOSFXP](https://github.com/cspjst/DOSFXP), where its README sets out the reasoning in full.

- **Saturating:** every operation returns, and nothing traps. A result outside the range becomes `FXP_MAX` or `FXP_MIN`, including divide by zero. There is no INT 0 handler.
- **Angles are BAM8** (`fxp_bam8_t`, 256 steps a turn). Turning is `a += step`, it wraps for free, and sine and cosine are a 130-byte quarter table with no division. `FXP_DEG(30)` gives a constant from degrees.

| Header | Calls |
|---|---|
| `fxp_conversions.h` | `fxp_fix_int`, `fxp_fix_float`, `fxp_saturate`, `fxp_unfix_float`, `fxp_unfix_floor`, `_truncate`, `_ceiling`, `_round` |
| `fxp_operators.h` | `fxp_add`, `fxp_sub`, `fxp_mul`, `fxp_div`, `fxp_mod`, `fxp_pow2`, `fxp_sqrt` (a negative input sets `errno` to `EDOM`) |
| `fxp_trigonometry.h` | `fxp_sin`, `fxp_cos`, `FXP_DEG` |
| `fxp_parts.h` | `fxp_part_whole`, `fxp_part_frac` |
| `fxp_types.h`, `fxp_limits.h`, `fxp_constants.h` | `fxp16_t`, `fxp_bam8_t`, `FXP_MAX`, `FXP_MIN`, `FXP_ONE`, `FXP_PI`, `FXP_FIX_INT` |

The short calls are `#pragma aux` bodies, inlined with no call cost. `fxp_div`, the square root and the trig functions are 8086 assembly.

## Dependencies

None.
