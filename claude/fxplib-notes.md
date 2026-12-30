# FXPLIB notes

Owner: Jeremy; Claude keeps it current at the end of each session. Read `claude/claude-agreement.md` first.

## Start here (handover, 29 Dec 2026)

FXPLIB was scaffolded on 29 Dec 2026 by Claude, at Jeremy's request, with LIBFORGE's setup guide. It is to be based on Jeremy's DOSFXP (`cspjst/DOSFXP`, Aug to Sep 2026), but lighter, with no INT 0 handler and no DOSLIB vendoring (Jeremy, 29 Dec).

- **Done:** the scaffold (version 0.0.0, prefix `fxp_`, no dependencies), the shared files from `LIBFORGE/sync.sh FXPLIB`, and FXPLIB added to LIBFORGE's agreement, CLAUDE.md, README and setup guide, synced to every repo. The guide's banner table gained P and X. `TEST.exe` prints `FXPLIB! v 0.0.0` in DOSBox-X, and `FXP.lib` builds with no warnings. GitHub and the Trello board followed the same evening (Decisions, 7).
- **The description (Jeremy chose it, 29 Dec):** "C99/8086 library for 16-bit 10:6 fixed-point maths: saturating arithmetic, square root and BAM8 trigonometry." It's in `README.md.in`, and goes on GitHub when the repo is made.
- **Released 0.1.0** (30 Dec, Jeremy's request), and vendored into ACTORLIB, whose demos now use it.
- **Next:** the Todo cards: the register-preservation harness, and the run on 86Box then the real XT.

## The port (Claude, at Jeremy's request, as workshop under his name; 29 Dec 2026)

Jeremy: "looped fxp-sqrt you are granted the port write under workshop". The decisions below are all carried out.

- **Files:** the format headers (`fxp_types.h`, `_limits.h`, `_constants.h`, `_parts.h`) and `fxp_conversions.h` / `.c`, plus:
  - `fxp_operators.h` / `.c`: the `fxp_sqrt` wrapper sets `EDOM`;
  - the asm: `fxp_div.asm`, `fxp_isqrt.asm` (looped) and `fxp_trigonometry.asm` (the BAM8 table in the code segment);
  - `fxp_trigonometry.h`;
  - `TEST/test_fxp.c` / `.h` (Claude's own, "Written by Claude");
  - `main.c`, which runs the tests and returns the number of failed groups;
  - the CMake rules for `.asm` (as CGALIB's).
- **Not carried over from DOSFXP:** the INT 0 handler, and DOSLIB with it, and the degree tables. There's a new type, `fxp_bam8_t`, and new constants, `FXP_HALF`, `FXP_PI` and `FXP_FIX_INT`.
- **Unfix calls, now branch-free `#pragma aux`:**
  - truncate biases a negative value with `cwd ; and dx, 63`;
  - ceiling is the floor plus the carry from `neg` of the fraction;
  - round is the floor plus fraction bit 5.

  Ceiling and round can no longer overflow at the top of the range; DOSFXP's `add ax, 32` first could.
- **`#pragma aux` jumps:** where a body jumps (`fxp_add`, `_sub`, `_mul`, `_mod`), the instructions it skips are written as bytes, so the offset is fixed. The inline assembler has no labels.
- **`fxp_div`:** it divides magnitudes with `DIV`, after a check that the high word is below the divisor. That same check also catches divide by zero, so there's no separate test. Proved: a fault run with the zero test removed still passed, since it changed nothing.
- **Found while testing: Watcom ignores `parm [al]`** on a `"*"` pragma. It pushed the byte, and `fxp_sin`'s RETF left 2 bytes on the stack at every call. The angle is now passed with `parm [ax]` (AL used, AH ignored). Worth knowing for any byte parameter to asm in RETROLIB.
- **Tests:** each call against a plain C reference model.
  - **Exhaustive:** all 65,536 values for the unfix calls, the float round trip and the parts; all 32,768 non-negative values for sqrt; all 256 angles for sin and cos.
  - **Grid:** add, sub, mul, div and mod on every 127th value crossed with itself, plus 16 edge values crossed with all 65,536. That's about 2.4 million checks per call.
  - **Result:** all 11 groups pass in DOSBox-X (33 s at cycles=max).
  - **Fault run:** a scratch build with three planted faults (add's saturation, one table entry, div's `neg`) failed exactly those three groups.
- **Built:** `FXP.lib` (11,776 bytes) with no warnings, and the audit passes with `--build`.
- **Test review and additions (Claude, 30 Dec):** Jeremy asked whether the tests were robust and comprehensive.
  - **Found in the library:** `fxp_fix_float` didn't saturate. A float outside the range wrapped in the cast, which C leaves undefined, against decision 1. It now clamps before the cast (workshop).
  - **Added:**
    - `fix_float` checked at every tie and every quarter between values, and outside the range;
    - every a against the b's either side of `fxp_mul`'s overflow curve and `fxp_div`'s quotient limit;
    - a million pseudo-random pairs per two-argument call;
    - `pow2` for every value.

    All 11 groups pass (57 s). A fault run with the clamp removed and `fxp_mul`'s range check off by one failed fix, mul and sqrt (pow2).
  - **On Trello, not done:** a register-preservation harness, since `modify exact` lists are checked only by reading; and a run on 86Box, since the flag behaviour so far is DOSBox-X's.
- **Not done:** nothing yet run on 86Box or the real XT. (Released as 0.1.0 on 30 Dec.)

## Decisions (Jeremy, 29 Dec 2026)

Taken one at a time after the review below. The Trello board (https://trello.com/b/ZbNdYWWv/fxplib) has a Todo card for each part of the port.

1. **Saturate everywhere.** Every operation returns; nothing traps. `fxp_div` saturates on divide by zero and on overflow. `fxp_mod` returns 0 for y = 0 and for -32768 mod -1. A negative `fxp_sqrt` sets `errno = EDOM` and returns 0.
2. **Angles are BAM8:** a `uint8_t`, 256 steps a turn, with a 65-entry quarter table, no `idiv`, and an `FXP_DEG(d)` macro for constants. This retires DOSFXP's degree tables and their fractional-angle bug.
3. **The float conversions stay as they are** (option c). Calling `fxp_saturate`, `_truncate` or `_ceiling` links the float emulator too, since they share `fxp_conversions.c` with `fxp_fix_float`.
4. **The asm is split by size:** `#pragma aux` for the short ones (`fxp_mul`, `_mod`, `_add`, `_sub`, the unfix family), and `.asm` files declared with `#pragma aux "*"` for the long ones (`fxp_div`, `_sqrt`, `_sin`, `_cos`).
5. **All four small fixes:** write `fxp_add` and `fxp_sub` (saturating); `static inline` in headers; only `FXP_MAX` and `FXP_MIN`; RETROLIB `@author` headers.
6. **The description:** "C99/8086 library for 16-bit 10:6 fixed-point maths: saturating arithmetic, square root and BAM8 trigonometry."
7. **GitHub and Trello:** both created by Claude. The repo is public at https://github.com/cspjst/FXPLIB, with topics fixed-point, math and trigonometry as well as the shared six.

8. **`fxp_sqrt` looped** (22 bytes, about 31% slower than unrolled). **The port written by Claude, as workshop** (Jeremy, 29 Dec).

## DOSFXP review (Claude, 29 Dec 2026)

Read in full: `src/FXP/` (the library) and `src/TEST/`. `DOSFXP/` is a byte-identical second copy of `src/`.

**What carries over well**
- The format: `fxp16_t`, a signed 10:6 value in an `int16_t`, with the README's reasoning for it (range, pi to 0.031%, one plane for CGA, HGA and VGA).
- `fxp_mul`: `imul`, a clamp on the high word, then an unrolled 6-bit shift. Correct and tight.
- `fxp_sqrt`: the digit-by-digit method, exhaustively checked against a double oracle (per its comment). It needs a new answer for negative input (below).
- `fxp_unfix_floor`, `_round` (as `#pragma aux`), `_truncate`, `_ceiling`, `fxp_saturate`, and the parts macros.
- The tests (`test_fxp*.h`), apart from the INT 0 ones.

**The INT 0 dependency, and what replaces it**
- DOSLIB is used only by `fxp_int0_handler.c` (`dos_get/set_interrupt_vector`, print string, terminate) and `test_fxp_int0.h`. Dropping the handler drops DOSLIB, and BIOSLIB with it, since DOSFXP's CMake compiles both.
- Three things rely on INT 0 now, and each needs a guard instead:
  - `fxp_div`: there's no check before `idiv`. Divide by zero, or a quotient outside 16 bits (e.g. 511 / 0.5), raises INT 0. On a 286 or later it loops forever, as its own comment says. A guard: divisor 0 saturates by the dividend's sign; otherwise divide magnitudes with `div`, after checking the dividend's high word is below the divisor, and saturate if the quotient is over 32767 (32768 when negative). That costs about 20 cycles, and `fxp_div` then always returns, like `fxp_mul`.
  - `fxp_mod`: y = 0, and `-32768 mod -1`, both raise INT 0. They need the same guards.
  - `fxp_sqrt`: negative input executes `int 0` deliberately, as a panic. Without a handler, this needs another answer: return 0, return `FXP_MIN`, or set `errno = EDOM`. That's Jeremy's decision.

**Defects found**
- **`fxp_sin` and `fxp_cos` misread the table when the angle's fraction is 0.5 or more.** Proved in DOSBox-X on 29 Dec: `fxp_sin` at 90.5 degrees returns 16384 (256.0), not 64 (1.0), and `fxp_cos` returns -256. After the `idiv`, `dx` is 64 x degrees + fraction, and five `shr`s give 2 x degrees + bit 5 of the fraction. That's an odd byte offset, so the word read straddles two entries. Fix: `and dx, 0FFFEh` before the read. Whole-degree angles are right, which is why the tests pass.
- **`fxp_add` and `fxp_sub` are declared but never defined.** A call fails at link time.
- **9 compiler warnings in the old build** (DOSFXP's `bin/*.err`), so `transfer.sh` would refuse it:
  - 7 x W107, from functions whose result is left in AX by `__asm` with no `return`: `fxp_mul`, `_div`, `_mod`, `_sqrt`, `_sin`, `_unfix_truncate`, `_unfix_ceiling`;
  - a W202 for an unused `old_int0_handler`;
  - a W202 in a test.

  The usual RETROLIB answer is `#pragma aux` (as `fxp_unfix_floor` already is) or a separate `.asm` with a `#pragma aux "*" parm [...]` declaration, as CGALIB does.
- **The trig header doesn't match the code.** It describes a BAM8 64-entry quarter table, but the code uses two 361-entry degree tables. The `FXP_BAM8_*` defines are unused, and entry 360 is never read.
- **`inline` functions in headers** (`fxp_fix_int`, `fxp_unfix_float`, `fxp_pow2`) are plain C99 `inline`, with no `static` and no external definition anywhere. That's fragile across translation units. `static inline` or macros would be safer.
- **`FXP_NINFINITY` is -32767, but `FXP_MIN` is -32768,** and `fxp_saturate` compares with one and returns the other. Not wrong, but confusing.

**Lighter (the options, for Jeremy to choose)**
- **Floating point:** `fxp_fix_float` and `fxp_unfix_float` pull in Watcom's 8087 emulator, several KB on an XT without an 8087. They could go in their own file, used only by the tests, or behind `#ifdef`.
- **Trig tables:** 2 x 361 words is 1,444 bytes, plus an `idiv` (about 165 cycles on an 8088) per call. Options:
  - keep degrees, but use one 91-entry quarter table with symmetry (182 bytes; cos is sin + 90);
  - or take the angle in BAM8 (256 steps a turn, a `uint8_t`), with a 65-entry quarter table (130 bytes) and no division at all. A wrap is then free. The header's own comment points this way, and ACTORLIB's demos already use a 256-step table.
- **`fxp_sqrt`** is 240 bytes unrolled, or 22 looped. The source keeps both, with the measured trade-off.
- **Compiler flags:** DOSFXP used `-ot -e1`. The siblings use `-ox -os` and no stack checking. The scaffold's CMake follows the siblings.

**Conventions to bring across**
- **File headers:** DOSFXP uses "Copyright (C) 2026 Dr Jeremy Thornton"; RETROLIB uses `@author` / `@copyright` Jeremy Simon Thornton.
- **Tests:** DOSFXP's tests are code in `.h` files with asserts; the siblings put tests in `src/TEST/`, so the folder carries over.
