/*
 * test_wave.c - SPEC S17, the arithmetic of wave digits, held against the
 * phase arithmetic it names.
 *
 * The rules are restated here on phases alone (int64, no reflection): a
 * digit is its phase p in Z_4M, and
 *     (+)  is p1 + p2,  (-)W is -p,  (-) is p1 - p2,  (x) is p1 * signed(p2),
 * all mod 4M; the digit of a phase comes from S4.1's table, which this file
 * spells out once more. Every pair of digits of every M from 1 to 40 is
 * checked, then pseudo-random pairs at large M up to FRC_WAVE_MAX_EXTREME.
 * Interference is not a phase operation: it is held against S17.4 restated
 * on amplitudes. The written form is checked by round trips through
 * frc_format_wave, frc_to_ascii and frc_parse_wave, and at every buffer size.
 * SPEC's own examples are in test_spec.c, the header's edges in test_header.c.
 */
#include <stdlib.h>

#include "fractonica.h"
#include "frc_test.h"

static int64_t mod64(int64_t a, int64_t q)
{
    int64_t r = a % q;
    return r < 0 ? r + q : r;
}

/* S4.1: the value and the dot of state p of a glyph with extreme m. */
static void expected_digit(int64_t m, int64_t p, int32_t *x, int8_t *sigma)
{
    p = mod64(p, 4 * m);
    if (p <= m) {
        *x = (int32_t)p;
        *sigma = 1;
    } else if (p < 3 * m) {
        *x = (int32_t)(2 * m - p);
        *sigma = -1;
    } else {
        *x = (int32_t)(p - 4 * m);
        *sigma = 1;
    }
}

static int is_digit(const frc_wave_t *w, int64_t m, int64_t p)
{
    int32_t x;
    int8_t sigma;
    expected_digit(m, p, &x, &sigma);
    return w->x == x && w->sigma == sigma;
}

static int64_t signed_phase(int64_t m, int64_t p)
{
    p = mod64(p, 4 * m);
    return p > 2 * m ? p - 4 * m : p;
}

/* Every operation on one pair of phases, against the phase arithmetic. */
static void check_pair(uint32_t m, int64_t pa, int64_t pb)
{
    const int64_t mm = m;
    const int64_t q = 4 * mm;
    frc_wave_t a;
    frc_wave_t b;
    frc_wave_t w;
    frc_wave_sum_t sum;
    frc_wave_scale_t scale;
    frc_wave_pair_t pair;
    frc_wave_interference_t inter;
    uint32_t phase;
    int64_t y;
    int rule;

    CHECK(frc_wave_at_phase(m, pa, &a) == FRC_OK && is_digit(&a, mm, pa));
    CHECK(frc_wave_at_phase(m, pb, &b) == FRC_OK && is_digit(&b, mm, pb));

    /* (+): the phase sum, the one formula and its three rules */
    CHECK(frc_wave_add(m, &a, &b, &sum) == FRC_OK);
    CHECK(is_digit(&sum.out, mm, pa + pb));
    rule = (a.sigma > 0 && b.sigma > 0) ? 1 : (a.sigma != b.sigma) ? 2 : 3;
    y = rule == 1 ? (int64_t)a.x + b.x : rule == 3 ? -((int64_t)a.x + b.x)
        : (a.sigma < 0 ? (int64_t)a.x - b.x : (int64_t)b.x - a.x);
    CHECK(sum.rule == rule && sum.raw == y && sum.raw_sigma == (rule == 2 ? -1 : 1));
    CHECK(sum.addend.x == b.x && sum.addend.sigma == b.sigma);
    CHECK(sum.bounce == (y > mm ? FRC_BOUNCE_CREST : y < -mm ? FRC_BOUNCE_TROUGH
                         : (y == mm || y == -mm) ? FRC_BOUNCE_TOUCH : FRC_BOUNCE_NONE));
    CHECK(frc_wave_phase(m, &sum.out, &phase) == FRC_OK && phase == (uint32_t)mod64(pa + pb, q));

    /* (-)W and (-) */
    CHECK(frc_wave_negate(m, &b, &w) == FRC_OK && is_digit(&w, mm, -pb) && w.x == -b.x);
    CHECK(frc_wave_subtract(m, &a, &b, &sum) == FRC_OK && is_digit(&sum.out, mm, pa - pb));
    CHECK(is_digit(&sum.addend, mm, -pb));

    /* (x) */
    CHECK(frc_wave_scale(m, &a, &b, &scale) == FRC_OK);
    CHECK(scale.factor == (uint32_t)mod64(pa, q) && scale.times == signed_phase(mm, pb));
    CHECK(scale.product == (int64_t)scale.factor * scale.times);
    CHECK(scale.phase == (uint32_t)mod64(scale.product, q) && is_digit(&scale.out, mm, scale.product));

    /* beat and carrier, and what comes back from them */
    CHECK(frc_wave_pair(m, &a, &b, &pair) == FRC_OK);
    CHECK(is_digit(&pair.beat, mm, pa - pb) && is_digit(&pair.carrier, mm, pa + pb));
    CHECK(is_digit(&pair.first[0], mm, mod64(pa, 2 * mm)) && is_digit(&pair.first[1], mm, mod64(pa, 2 * mm) + 2 * mm));
    CHECK(is_digit(&pair.second[0], mm, mod64(pb, 2 * mm)) && is_digit(&pair.second[1], mm, mod64(pb, 2 * mm) + 2 * mm));
    CHECK((pair.first[0].x == a.x && pair.first[0].sigma == a.sigma) || (pair.first[1].x == a.x && pair.first[1].sigma == a.sigma));

    /* [+], S17.4 restated on amplitudes */
    CHECK(frc_wave_interfere(m, &a, &b, &inter) == FRC_OK);
    {
        int64_t s = (int64_t)a.x + b.x;
        int64_t v1 = a.sigma * (mm - llabs(a.x));
        int64_t v2 = b.sigma * (mm - llabs(b.x));
        int sigma = (v1 + v2 > 0) ? 1 : (v1 + v2 < 0) ? -1 : a.sigma;
        int carry = s > mm ? 1 : s < -mm ? -1 : 0;
        int64_t low = s - carry * (2 * mm + 1);
        int64_t one = s > mm ? 2 * mm - s : s < -mm ? -2 * mm - s : s;
        int one_sigma = (s > mm || s < -mm) ? -sigma : sigma;
        CHECK(inter.sum == s && inter.velocity[0] == v1 && inter.velocity[1] == v2 && inter.net == v1 + v2);
        CHECK(inter.sigma == sigma && inter.carry == carry);
        CHECK(inter.out.x == one && inter.out.sigma == ((one == mm || one == -mm) ? 1 : one_sigma));
        CHECK(inter.low.x == low && llabs(low) <= mm && inter.low.sigma == ((low == mm || low == -mm) ? 1 : sigma));
        CHECK(carry * (2 * mm + 1) + inter.low.x == s);
    }
}

static void test_every_pair(void)
{
    uint32_t m;
    int64_t pa;
    int64_t pb;

    TEST_SECTION("every pair of digits, M = 1 .. 40");
    for (m = 1; m <= 40; m++) {
        for (pa = 0; pa < 4 * (int64_t)m; pa++) {
            for (pb = 0; pb < 4 * (int64_t)m; pb++) {
                check_pair(m, pa, pb);
            }
        }
    }
}

/* A small LCG: the same pairs on every run. */
static uint64_t lcg_state = 0x2545F4914F6CDD1DULL;
static uint64_t next_random(void)
{
    lcg_state = lcg_state * 6364136223846793005ULL + 1442695040888963407ULL;
    return lcg_state >> 11;
}

static void test_large_extremes(void)
{
    static const uint32_t EXTREMES[] = {
        121u,                    /* (3^5 - 1) / 2: the largest glyph of S4  */
        610351562u,              /* (5^13 - 1) / 2                          */
        581130733u,              /* (3^19 - 1) / 2                          */
        FRC_WAVE_MAX_EXTREME - 1u,
        FRC_WAVE_MAX_EXTREME,
    };
    size_t i;
    int k;

    TEST_SECTION("pairs at large M, up to FRC_WAVE_MAX_EXTREME");
    for (i = 0; i < sizeof EXTREMES / sizeof EXTREMES[0]; i++) {
        const int64_t q = 4 * (int64_t)EXTREMES[i];
        /* the corners: 0, the extremes, the node, the last state */
        const int64_t at[5] = { 0, q / 4, q / 2, 3 * q / 4, q - 1 };
        int c;
        int d;
        for (c = 0; c < 5; c++) {
            for (d = 0; d < 5; d++) {
                check_pair(EXTREMES[i], at[c], at[d]);
                check_pair(EXTREMES[i], at[c] + 1 < q ? at[c] + 1 : 0, at[d] > 0 ? at[d] - 1 : q - 1);
            }
        }
        for (k = 0; k < 20000; k++) {
            check_pair(EXTREMES[i], (int64_t)(next_random() % (uint64_t)q), (int64_t)(next_random() % (uint64_t)q));
        }
    }
}

static void test_phases(void)
{
    uint32_t m;
    int64_t p;
    frc_wave_t w;
    uint32_t phase;
    int32_t s;

    TEST_SECTION("phases: round trips, any whole number, the signed phase");
    for (m = 1; m <= 60; m++) {
        for (p = -12 * (int64_t)m; p < 12 * (int64_t)m; p++) {
            CHECK(frc_wave_at_phase(m, p, &w) == FRC_OK && is_digit(&w, m, p));
            CHECK(frc_wave_phase(m, &w, &phase) == FRC_OK && phase == (uint32_t)mod64(p, 4 * (int64_t)m));
            CHECK(frc_wave_signed_phase(m, p, &s) == FRC_OK && s == signed_phase(m, p) && s > -2 * (int32_t)m && s <= 2 * (int32_t)m);
        }
    }
    /* the ends of int64_t */
    m = FRC_WAVE_MAX_EXTREME;
    CHECK(frc_wave_at_phase(m, INT64_MIN, &w) == FRC_OK && is_digit(&w, m, mod64(INT64_MIN, 4 * (int64_t)m)));
    CHECK(frc_wave_at_phase(m, INT64_MAX, &w) == FRC_OK && is_digit(&w, m, mod64(INT64_MAX, 4 * (int64_t)m)));
    CHECK(frc_wave_signed_phase(m, INT64_MIN, &s) == FRC_OK && s == signed_phase(m, INT64_MIN));
}

static void test_reflection(void)
{
    uint32_t m;
    int32_t y;
    int sigma;
    frc_wave_t w;
    frc_bounce_t bounce;
    uint32_t phase;

    TEST_SECTION("R(y, sigma) keeps the phase sigma y + M (1 - sigma)");
    for (m = 1; m <= 40; m++) {
        const int32_t mm = (int32_t)m;
        for (y = -2 * mm; y <= 2 * mm; y++) {
            for (sigma = -1; sigma <= 1; sigma += 2) {
                CHECK(frc_wave_reflect(m, y, sigma, &w, &bounce) == FRC_OK);
                CHECK(frc_wave_phase(m, &w, &phase) == FRC_OK
                      && phase == (uint32_t)mod64((int64_t)sigma * y + (int64_t)mm * (1 - sigma), 4 * (int64_t)mm));
                CHECK(bounce == (y > mm ? FRC_BOUNCE_CREST : y < -mm ? FRC_BOUNCE_TROUGH
                                 : (y == mm || y == -mm) ? FRC_BOUNCE_TOUCH : FRC_BOUNCE_NONE));
                CHECK(w.x >= -mm && w.x <= mm && (w.sigma == 1 || (w.sigma == -1 && w.x != mm && w.x != -mm)));
            }
        }
    }
}

static void test_written_form(void)
{
    uint32_t m;
    int64_t p;
    frc_wave_t w;
    frc_wave_t back;
    char text[32];
    char plain[32];
    int n;
    int dropped;
    size_t size;

    TEST_SECTION("written form: every digit back from its text and its ASCII");
    for (m = 1; m <= 40; m++) {
        for (p = 0; p < 4 * (int64_t)m; p++) {
            CHECK(frc_wave_at_phase(m, p, &w) == FRC_OK);
            n = frc_format_wave(m, &w, text, sizeof text);
            CHECK(n > 0 && (size_t)n == strlen(text));
            CHECK(frc_parse_wave(m, text, &back, &dropped) == FRC_OK && back.x == w.x && back.sigma == w.sigma && dropped == 0);
            CHECK(frc_to_ascii(text, plain, sizeof plain) >= 0);
            CHECK(frc_parse_wave(m, plain, &back, NULL) == FRC_OK && back.x == w.x && back.sigma == w.sigma);
            /* ASCII: "-" for the minus, "^" for the dot, nothing else */
            {
                char expected[32];
                snprintf(expected, sizeof expected, "%d%s", (int)w.x, w.sigma < 0 ? "^" : "");
                CHECK(strcmp(plain, expected) == 0);
            }
        }
    }

    TEST_SECTION("written form: groups, the longest text, every buffer size");
    m = FRC_WAVE_MAX_EXTREME;
    w.x = -(int32_t)(FRC_WAVE_MAX_EXTREME - 1u);
    w.sigma = -1;
    n = frc_format_wave(m, &w, text, sizeof text);
    CHECK(n == 24 && strcmp(text, "\xE2\x88\x92" "1\xE2\x80\xAF" "073\xE2\x80\xAF" "741\xE2\x80\xAF" "822\xCC\x87") == 0);
    CHECK(frc_parse_wave(m, text, &back, NULL) == FRC_OK && back.x == w.x && back.sigma == -1);
    for (size = 0; size <= 25; size++) {
        char small[32];
        memset(small, 'Z', sizeof small);
        n = frc_format_wave(m, &w, size == 0 ? NULL : small, size);
        if (size >= 25) {
            CHECK(n == 24 && strcmp(small, text) == 0);
        } else {
            CHECK(n == FRC_ERR_BUFFER);
            /* a clean prefix: never half of the minus, a space or the dot */
            if (size > 0) {
                CHECK(strlen(small) < size && strncmp(small, text, strlen(small)) == 0);
                CHECK(frc_to_ascii(small, plain, sizeof plain) >= 0 && strchr(plain, '?') == NULL);
            }
        }
    }
    w.x = (int32_t)FRC_WAVE_MAX_EXTREME;
    w.sigma = 1;
    CHECK(frc_format_wave(m, &w, text, sizeof text) == 19 && strcmp(text, "1\xE2\x80\xAF" "073\xE2\x80\xAF" "741\xE2\x80\xAF" "823") == 0);
}

static void test_reading(void)
{
    static const struct { const char *text; frc_status_t status; int32_t x; int8_t sigma; int dropped; } CASES[] = {
        { "9", FRC_OK, 9, 1, 0 },
        { "9^", FRC_OK, 9, -1, 0 },
        { "9.", FRC_OK, 9, -1, 0 },
        { "9\xCC\x87", FRC_OK, 9, -1, 0 },
        { "9\xCB\x99", FRC_OK, 9, -1, 0 },
        { " -9 ^ ", FRC_OK, -9, -1, 0 },
        { "\xE2\x88\x92" "9", FRC_OK, -9, 1, 0 },
        { "+9", FRC_OK, 9, 1, 0 },
        { "+ 9", FRC_OK, 9, 1, 0 },
        { "\t1\xC2\xA0" "2\n", FRC_OK, 12, 1, 0 },
        { "1\xE2\x80\xAF" "2", FRC_OK, 12, 1, 0 },
        { "1\xE2\x80\x89" "2", FRC_OK, 12, 1, 0 },
        { "007", FRC_OK, 7, 1, 0 },
        { "-0", FRC_OK, 0, 1, 0 },
        { "-0^", FRC_OK, 0, -1, 0 },
        { "0^", FRC_OK, 0, -1, 0 },
        { "12", FRC_OK, 12, 1, 0 },
        { "12^", FRC_OK, 12, 1, 1 },
        { "-12.", FRC_OK, -12, 1, 1 },
        { "13", FRC_ERR_RANGE, 0, 0, 0 },
        { "-13^", FRC_ERR_RANGE, 0, 0, 0 },
        { "99999999999999999999999999", FRC_ERR_RANGE, 0, 0, 0 },
        { "", FRC_ERR_PARSE, 0, 0, 0 },
        { "   ", FRC_ERR_PARSE, 0, 0, 0 },
        { "-", FRC_ERR_PARSE, 0, 0, 0 },
        { "^", FRC_ERR_PARSE, 0, 0, 0 },
        { "^9", FRC_ERR_PARSE, 0, 0, 0 },
        { "9^^", FRC_ERR_PARSE, 0, 0, 0 },
        { "9^1", FRC_ERR_PARSE, 0, 0, 0 },
        { "1.5", FRC_ERR_PARSE, 0, 0, 0 },
        { "--9", FRC_ERR_PARSE, 0, 0, 0 },
        { "9-", FRC_ERR_PARSE, 0, 0, 0 },
        { "9x", FRC_ERR_PARSE, 0, 0, 0 },
        { "\xC0\x80", FRC_ERR_PARSE, 0, 0, 0 },
        { "\xFF" "9", FRC_ERR_PARSE, 0, 0, 0 },
        { "99999999999999999999999999x", FRC_ERR_PARSE, 0, 0, 0 },
    };
    size_t i;
    frc_wave_t w;
    int dropped;

    TEST_SECTION("reading: every form, every refusal (M = 12)");
    for (i = 0; i < sizeof CASES / sizeof CASES[0]; i++) {
        w.x = 77;
        w.sigma = 7;
        dropped = 5;
        CHECK_EQ_I64(frc_parse_wave(12, CASES[i].text, &w, &dropped), CASES[i].status);
        if (CASES[i].status == FRC_OK) {
            CHECK(w.x == CASES[i].x && w.sigma == CASES[i].sigma && dropped == CASES[i].dropped);
        } else {
            CHECK(w.x == 77 && w.sigma == 7 && dropped == 5);
        }
    }
}

int main(void)
{
    test_every_pair();
    test_large_extremes();
    test_phases();
    test_reflection();
    test_written_form();
    test_reading();
    return TEST_SUMMARY("wave");
}
