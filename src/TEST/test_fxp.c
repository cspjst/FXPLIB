/**
 * FXPLIB tests: every call against a plain C reference model. Written by Claude.
 *
 * One-argument calls are checked for all 65,536 inputs (sqrt for all 32,768 non-negative ones, trig for all 256
 * angles; fix_float for every tie and quarter between them, and outside the range). Two-argument calls are
 * checked on a grid of every 127th value crossed with itself, the edge values crossed with everything, a
 * million pseudo-random pairs, and for mul and div, every a against the b's either side of where the result
 * stops fitting. Each group prints its failure count and its first few failures.
 */
#include "test_fxp.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>

#include "../FXP/fxp_constants.h"
#include "../FXP/fxp_conversions.h"
#include "../FXP/fxp_limits.h"
#include "../FXP/fxp_operators.h"
#include "../FXP/fxp_parts.h"
#include "../FXP/fxp_trigonometry.h"
#include "../FXP/fxp_types.h"

#define TEST_SHOW       3       // failures printed per group
#define TEST_STEP       127     // grid step for two-argument calls
#define TEST_RANDOM     1000000L // pseudo-random pairs per two-argument call

static const int16_t EDGES[] = { -32768, -32767, -32704, -64, -33, -32, -31, -1, 0, 1, 31, 32, 33, 64, 32704, 32767 };
#define EDGE_COUNT      (sizeof(EDGES) / sizeof(EDGES[0]))

static uint32_t failures;       // in the current group: 32 bits, as a broken call can fail more than 65,535 checks

static void fail1(const char* what, int32_t x, int32_t got, int32_t want) {
    if (failures++ < TEST_SHOW) printf("  %s(%ld) = %ld, want %ld\n", what, x, got, want);
}

static void fail2(const char* what, int32_t x, int32_t y, int32_t got, int32_t want) {
    if (failures++ < TEST_SHOW) printf("  %s(%ld, %ld) = %ld, want %ld\n", what, x, y, got, want);
}

static uint16_t report(const char* group) {
    printf("%-12s %s (%lu)\n", group, failures ? "FAIL" : "pass", failures);
    return failures ? 1 : 0;
}

// the macros, checked at compile time: a false one makes an array of size -1, and the build stops
typedef char check_fix_int[FXP_FIX_INT(3) == 192 ? 1 : -1];
typedef char check_deg_0[FXP_DEG(0) == 0 ? 1 : -1];
typedef char check_deg_30[FXP_DEG(30) == 21 ? 1 : -1];
typedef char check_deg_90[FXP_DEG(90) == 64 ? 1 : -1];
typedef char check_deg_m90[FXP_DEG(-90) == 192 ? 1 : -1];
typedef char check_deg_360[FXP_DEG(360) == 0 ? 1 : -1];

// --- reference models, in 32 bits ---

static int32_t ref_clamp(int32_t n) {
    return n > FXP_MAX ? FXP_MAX : n < FXP_MIN ? FXP_MIN : n;
}

static int32_t ref_floor64(int32_t n) {          // floor(n / 64), not relying on >> of a negative
    int32_t q = n / 64;                          // C99: toward zero
    return (n % 64 != 0 && n < 0) ? q - 1 : q;
}

static int32_t ref_div(int32_t a, int32_t b) {
    if (b == 0) return a >= 0 ? FXP_MAX : FXP_MIN;
    return ref_clamp((a * 64) / b);              // C99: toward zero
}

static int32_t ref_mod(int32_t a, int32_t b) {
    if (b == 0 || b == -1) return 0;
    return a % b;                                // C99: the dividend's sign
}

static int32_t ref_isqrt(int32_t w) {            // floor(sqrt(w)), exact
    int32_t r = (int32_t)sqrt((double)w);
    while (r * r > w) --r;
    while ((r + 1) * (r + 1) <= w) ++r;
    return r;
}

static int32_t ref_sin(int a) {                  // as the table was built: round half away from zero
    double v = sin(a * 3.14159265358979323846 / 128.0) * 64.0;
    return (int32_t)(v >= 0 ? floor(v + 0.5) : -floor(-v + 0.5));
}

// --- groups ---

static uint16_t test_unfix() {
    int32_t i;
    failures = 0;
    for (i = -32768L; i <= 32767L; ++i) {
        fxp16_t x = (fxp16_t)i;
        int32_t f = ref_floor64(i);
        if (fxp_unfix_floor(x) != f) fail1("floor", i, fxp_unfix_floor(x), f);
        if (fxp_unfix_truncate(x) != i / 64) fail1("truncate", i, fxp_unfix_truncate(x), i / 64);
        if (fxp_unfix_ceiling(x) != f + (i % 64 != 0)) fail1("ceiling", i, fxp_unfix_ceiling(x), f + (i % 64 != 0));
        if (fxp_unfix_round(x) != ref_floor64(i + 32)) fail1("round", i, fxp_unfix_round(x), ref_floor64(i + 32));
    }
    return report("unfix");
}

static uint16_t test_fix() {
    int32_t i;
    failures = 0;
    for (i = -32768L; i <= 32767L; ++i) {        // every value survives a trip through float
        fxp16_t x = (fxp16_t)i;
        if (fxp_fix_float(fxp_unfix_float(x)) != x) fail1("fix_float(unfix_float)", i, fxp_fix_float(fxp_unfix_float(x)), i);
    }
    for (i = FXP_MININT; i <= FXP_MAXINT; ++i)
        if (fxp_fix_int((int)i) != i * 64) fail1("fix_int", i, fxp_fix_int((int)i), i * 64);
    if (fxp_fix_float(511.984375f) != FXP_MAX) fail1("fix_float(511.984375)", 0, fxp_fix_float(511.984375f), FXP_MAX);
    if (fxp_fix_float(-512.0f) != FXP_MIN) fail1("fix_float(-512)", 0, fxp_fix_float(-512.0f), FXP_MIN);
    for (i = -32768L; i <= 32767L; ++i) {        // between values: a quarter rounds back, a tie rounds away from zero
        float q = ((float)i + (i >= 0 ? 0.25f : -0.25f)) / 64.0f;
        float t = ((float)i + (i >= 0 ? 0.5f : -0.5f)) / 64.0f;
        int32_t away = ref_clamp(i >= 0 ? i + 1 : i - 1);
        if (fxp_fix_float(q) != i) fail1("fix_float(quarter past)", i, fxp_fix_float(q), i);
        if (fxp_fix_float(t) != away) fail1("fix_float(tie past)", i, fxp_fix_float(t), away);
    }
    {                                            // outside the range: saturated (x 64 for the printout)
        static const float above[] = { 511.99f, 512.0f, 600.0f, 1000.0f, 32768.0f, 1.0e30f };
        uint16_t k;
        for (k = 0; k < sizeof(above) / sizeof(above[0]); ++k) {
            if (fxp_fix_float(above[k]) != FXP_MAX) fail1("fix_float(above, x64)", (int32_t)(above[k] * 64.0f), fxp_fix_float(above[k]), FXP_MAX);
            if (fxp_fix_float(-above[k] - 0.02f) != FXP_MIN) fail1("fix_float(below, x64)", (int32_t)(-above[k] * 64.0f), fxp_fix_float(-above[k] - 0.02f), FXP_MIN);
        }
    }
    return report("fix");
}

static uint16_t test_saturate() {
    static const int32_t cases[] = { -100000L, -32769L, -32768L, -1L, 0L, 1L, 32767L, 32768L, 100000L };
    uint16_t i;
    failures = 0;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        if (fxp_saturate(cases[i]) != ref_clamp(cases[i])) fail1("saturate", cases[i], fxp_saturate(cases[i]), ref_clamp(cases[i]));
    return report("saturate");
}

static uint16_t test_parts() {
    int32_t i;
    failures = 0;
    for (i = -32768L; i <= 32767L; ++i) {
        fxp16_t x = (fxp16_t)i;
        int32_t back = (int32_t)fxp_part_whole(x) * 64 + fxp_part_frac(x);
        if (back != i) fail1("part_whole * 64 + part_frac", i, back, i);
    }
    return report("parts");
}

// one two-argument call, x and y on the grid plus the edges crossed with everything
typedef int32_t (*ref2_t)(int32_t, int32_t);
typedef fxp16_t (*op2_t)(fxp16_t, fxp16_t);

static void check2(const char* what, op2_t op, ref2_t ref, int32_t a, int32_t b) {
    int32_t got = op((fxp16_t)a, (fxp16_t)b);
    int32_t want = ref(a, b);
    if (got != want) fail2(what, a, b, got, want);
}

static uint32_t lcg;                             // pseudo-random: the same sequence every run

static int16_t next_random() {
    lcg = lcg * 1103515245UL + 12345UL;
    return (int16_t)(lcg >> 16);
}

static void sweep2(const char* what, op2_t op, ref2_t ref) {
    int32_t a, b, n;
    uint16_t e;
    for (a = -32768L; a <= 32767L; a += TEST_STEP)
        for (b = -32768L; b <= 32767L; b += TEST_STEP) check2(what, op, ref, a, b);
    for (e = 0; e < EDGE_COUNT; ++e)
        for (b = -32768L; b <= 32767L; ++b) {
            check2(what, op, ref, EDGES[e], b);
            check2(what, op, ref, b, EDGES[e]);
        }
    lcg = 1;
    for (n = 0; n < TEST_RANDOM; ++n) {
        a = next_random();
        b = next_random();
        check2(what, op, ref, a, b);
    }
}

// every a against the b's either side of where a * b leaves fxp16_t: |a * b| = 2^21 (the high word passes -32..31)
static void boundary_mul(op2_t op, ref2_t ref) {
    int32_t a, t;
    int k;
    for (a = -32768L; a <= 32767L; ++a) {
        if (a == 0) continue;
        t = 2097152L / a;                        // 2^21 / a, toward zero
        for (k = -2; k <= 2; ++k) {
            if (t + k >= -32768L && t + k <= 32767L) check2("mul", op, ref, a, t + k);
            if (-t + k >= -32768L && -t + k <= 32767L) check2("mul", op, ref, a, -t + k);
        }
    }
}

// every a against the b's either side of where a / b leaves fxp16_t: |a * 64 / b| = 32768
static void boundary_div(op2_t op, ref2_t ref) {
    int32_t a, t;
    int k;
    for (a = -32768L; a <= 32767L; ++a) {
        t = (a * 64) / 32768L;                   // the divisor that gives a quotient of about 32768
        for (k = -2; k <= 2; ++k) {
            if (t + k >= -32768L && t + k <= 32767L) check2("div", op, ref, a, t + k);
            if (-t + k >= -32768L && -t + k <= 32767L) check2("div", op, ref, a, -t + k);
        }
    }
}

// the pragma aux bodies inline only at a direct call, so each gets a function wrapper for sweep2
static fxp16_t call_add(fxp16_t a, fxp16_t b) { return fxp_add(a, b); }
static fxp16_t call_sub(fxp16_t a, fxp16_t b) { return fxp_sub(a, b); }
static fxp16_t call_mul(fxp16_t a, fxp16_t b) { return fxp_mul(a, b); }
static fxp16_t call_div(fxp16_t a, fxp16_t b) { return fxp_div(a, b); }
static fxp16_t call_mod(fxp16_t a, fxp16_t b) { return fxp_mod(a, b); }
static int32_t ref_add(int32_t a, int32_t b) { return ref_clamp(a + b); }
static int32_t ref_sub(int32_t a, int32_t b) { return ref_clamp(a - b); }
static int32_t ref_mul(int32_t a, int32_t b) { return ref_clamp(ref_floor64(a * b)); }

static uint16_t test_add() { failures = 0; sweep2("add", call_add, ref_add); return report("add"); }
static uint16_t test_sub() { failures = 0; sweep2("sub", call_sub, ref_sub); return report("sub"); }
static uint16_t test_mul() { failures = 0; sweep2("mul", call_mul, ref_mul); boundary_mul(call_mul, ref_mul); return report("mul"); }
static uint16_t test_div() { failures = 0; sweep2("div", call_div, ref_div); boundary_div(call_div, ref_div); return report("div"); }
static uint16_t test_mod() { failures = 0; sweep2("mod", call_mod, ref_mod); return report("mod"); }

static uint16_t test_sqrt() {
    int32_t i;
    failures = 0;
    for (i = 0; i <= 32767L; ++i) {
        int32_t want = ref_isqrt(i * 64);
        errno = 0;
        if (fxp_sqrt((fxp16_t)i) != want) fail1("sqrt", i, fxp_sqrt((fxp16_t)i), want);
        if (errno != 0) fail1("sqrt errno", i, errno, 0);
    }
    errno = 0;
    if (fxp_sqrt(-64) != 0) fail1("sqrt", -64, fxp_sqrt(-64), 0);
    if (errno != EDOM) fail1("sqrt(-1.0) errno", -64, errno, EDOM);
    errno = 0;
    fxp_sqrt(FXP_MIN);
    if (errno != EDOM) fail1("sqrt(-512.0) errno", FXP_MIN, errno, EDOM);
    for (i = -32768L; i <= 32767L; ++i) {        // pow2 for every value, against mul's reference
        int32_t want = ref_mul(i, i);
        if (fxp_pow2((fxp16_t)i) != want) fail1("pow2", i, fxp_pow2((fxp16_t)i), want);
    }
    return report("sqrt");
}

static uint16_t test_trig() {
    int a;
    failures = 0;
    for (a = 0; a < 256; ++a) {
        if (fxp_sin((fxp_bam8_t)a) != ref_sin(a)) fail1("sin", a, fxp_sin((fxp_bam8_t)a), ref_sin(a));
        if (fxp_cos((fxp_bam8_t)a) != ref_sin((a + 64) & 255)) fail1("cos", a, fxp_cos((fxp_bam8_t)a), ref_sin((a + 64) & 255));
    }
    return report("trig");
}

uint16_t test_fxp() {
    uint16_t failed = 0;
    failed += test_unfix();
    failed += test_fix();
    failed += test_saturate();
    failed += test_parts();
    failed += test_add();
    failed += test_sub();
    failed += test_mul();
    failed += test_div();
    failed += test_mod();
    failed += test_sqrt();
    failed += test_trig();
    printf("%u of 11 groups failed\n", failed);
    return failed;
}
