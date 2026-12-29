# FXPLIB historiography

Why FXPLIB is the way it is: what was considered, what was found, and who decided. Chapters run in date order. Earlier chapters are only changed to correct facts.

FXPLIB is RETROLIB's fixed-point maths library: C99 and 8086 asm under Open Watcom, large model, for the IBM PC, XT and clones.

---

## 1. DOSFXP, the forerunner (31 Aug to 12 Sep 2026; a reconstruction)

Built from DOSFXP's git log and source on 29 Dec 2026, not from a session.

- **31 Aug:** the repo, the README's case for the format, then limits and conversions. The format is a signed 10:6 value in an `int16_t`, -512 to +511.984 in steps of 1/64. It was chosen against the display modes of the 8088 era, with HGA's 720 pixels the largest dimension, as one resolution-independent plane, Y up, origin at the centre (README).
- **1 to 6 Sep:** `fxp_unfix_round`, the tests, then `fxp_div`.
- **7 to 9 Sep:** the INT 0 handler, and DOSLIB as a submodule to install it (`subpull.sh` converted an embedded copy). `fxp_div` relies on it: a divide by zero, or an overflowing quotient, raises INT 0. On a 286 or later, the CPU would otherwise loop forever on the faulting `idiv` (the comment on `fxp_div`). `fxp_sqrt` then raised INT 0 on purpose for negative input.
- **9 to 12 Sep:** `fxp_sqrt` (Martin Guy's abacus method, exhaustively checked), the trig table build, `fxp_mod`, then `fxp_sin` and `fxp_cos` from 361-entry degree tables.
- **8 Dec:** `.clangd` removed. That is the last commit.

## 2. FXPLIB founded (29 Dec 2026)

### 2.1 The request
Jeremy: "use lib forge to start a new repo FXPLIB and then have a look over dosfxp with a view to using it as a base for fxplib". He set two constraints at the outset: "i do not want to both with the int0 handler and fxplib be lighter and free of doslib vendoring".

### 2.2 What was done
- **The scaffold:** Claude ran LIBFORGE's setup guide for FXPLIB (prefix `fxp_`, no dependencies). The banner needed P and X, which the guide's glyph table lacked, so they were added there from the ANSI Shadow figlet font.
- **The shared files and lists:** `LIBFORGE/sync.sh FXPLIB` seeded the shared files. FXPLIB was added to the agreement, `CLAUDE.md`, LIBFORGE's README and the guide's list of libraries, and synced to every repo. The count is now nine.
- **Checked:** `TEST.exe` printed `FXPLIB! v 0.0.0` in DOSBox-X, and `FXP.lib` built with no warnings.
- **Not done yet:** it is a local repo only. The GitHub repo and the Trello board wait for Jeremy (guide steps 2 and 3).

### 2.3 What the review found
Claude reviewed DOSFXP as a base; the full list is in the notes (29 Dec).
- **The INT 0 constraint changes three functions.** DOSLIB was used only by the handler, so dropping one drops the other. But `fxp_div`, `fxp_mod` and `fxp_sqrt` relied on INT 0, and each needs a guard or a defined result instead.
- **One defect was proved in DOSBox-X:** `fxp_sin` and `fxp_cos` read a word at an odd offset when the angle's fraction is 0.5 or more. `fxp_sin` at 90.5 degrees gave 256.0. Whole-degree tests could not show it.
- **Lighter:** the biggest savings on offer are keeping floating point out of the library (Watcom's 8087 emulator), and a smaller trig table. A BAM8 angle with a 65-entry quarter table would also remove the `idiv`. Which to take is Jeremy's decision.

### 2.4 The decisions and the port (same evening)
- **Jeremy took the review one decision at a time** (his request: "give me one step at a time 7 is a lot in one go"):
  - saturate everywhere;
  - BAM8 angles;
  - the float conversions kept as they were;
  - asm split by size;
  - all four small fixes;
  - the BAM8 description;
  - GitHub and Trello by Claude;
  - a looped square root.
- **He then had Claude write the port as workshop** ("you are granted the port write under workshop").
- **Testing found a Watcom behaviour new to RETROLIB:** a `"*"` pragma with `parm [al]` pushes the byte instead. The asm's RETF then leaked 2 bytes a call, which showed up only as corrupted output in the test's failure path. Byte parameters go in AX.
- **The overflow check in `fxp_div` makes a separate zero test redundant:** a fault run showed that removing it changed nothing, so it was dropped.
- **All 11 test groups pass,** and a fault run showed they catch planted errors.
