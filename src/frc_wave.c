/*
 * frc_wave.c - SPEC S17: wave digits and their arithmetic.
 *
 *   frc_wave_phase / _at_phase / _signed_phase   a digit and its phase (S17.1)
 *   frc_wave_reflect                             R(y, sigma) (S17.2)
 *   frc_wave_negate / _add / _subtract           superposition (S17.3)
 *   frc_wave_interfere                           interference (S17.4)
 *   frc_wave_scale                               scaling (S17.5)
 *   frc_wave_pair                                beat and carrier (S17.6)
 *   frc_format_wave / frc_parse_wave             the written form (S17.7)
 *
 * THE MODEL
 *   A wave digit W = (x, sigma) is one of the 4M phases of a wave:
 *       phase(x, +1) = x mod 4M,   phase(x, -1) = (2M - x) mod 4M,
 *   which is the state index of S4.1. The operations work on x and sigma by
 *   integer sums and one reflection, never through a table, and each one that
 *   names a phase operation IS it (tests/test_wave.c checks every pair of
 *   digits for every M up to 40):
 *       W1 (+) W2 = R(s (s1 x1 + s2 x2), s), s = s1 s2      phase sum
 *       (-) W     = (-x, sigma)                              phase negation
 *       W1 (x) W2 = digit at phase(W1) * signed phase(W2)   phase product
 *   Why the sum is the phase sum: with u = sigma x, a digit's phase is
 *   u + M (1 - sigma) mod 4M (an extreme too, whichever its sigma). For
 *   y = s (u1 + u2), s y = u1 + u2, and M (1 - s1 s2) = M (2 - s1 - s2)
 *   mod 4M for each of the three pairs of signs; R(y, s) keeps the phase
 *   s y + M (1 - s) (a crest gives -s (2M - y) + M (1 + s), the same), so
 *   the result has phase u1 + u2 + M (2 - s1 - s2) = phase(W1) + phase(W2).
 *
 * INVARIANTS
 *   - 1 <= M <= FRC_WAVE_MAX_EXTREME = 2^30 - 1, so 4M < 2^32 (uint32_t),
 *     every raw amplitude |y| <= 2M < 2^31 (int32_t), and a scaling product
 *     |phase * signed phase| <= (4M - 1) 2M < 2^63 (int64_t). Sums that could
 *     leave int32_t before the range is known are taken in int64_t.
 *   - Inputs are read canonically (an extreme rises, whatever its sigma) and
 *     every digit written is canonical; outputs are written only on success.
 *   - Integer arithmetic only, no table, no catalogue: these functions exist
 *     under FRC_NO_FLOAT.
 *   - No struct is assigned, returned or passed by value, however small:
 *     xtensa-esp-elf-gcc -O0 copies even the 8-byte digit with memcpy
 *     (tools/check-cross.sh). Helpers read and write through pointers.
 */
#include "frc_internal.h"

/* The dots a reader takes besides U+0307 (FRC_I_CP_DOT_ABOVE). */
#define CP_SPACING_DOT_ABOVE 0x02D9u

/* A digit as computed inside this file: always canonical. */
typedef struct {
    int32_t x;
    int8_t sigma;
} wave_digit;

static int extreme_ok(uint32_t m)
{
    return m >= 1u && m <= FRC_WAVE_MAX_EXTREME;
}

/* `w` checked (|x| <= M; sigma +-1, or 0 at an extreme) and read canonically.
 * m <= 2^30 - 1, so (int32_t)m is exact. */
static int take(uint32_t m, const frc_wave_t *w, wave_digit *d)
{
    int32_t mm = (int32_t)m;

    if (w == NULL || w->x > mm || w->x < -mm) {
        return 0;
    }
    if (w->x == mm || w->x == -mm) {
        if (w->sigma < -1 || w->sigma > 1) {
            return 0;
        }
        d->sigma = 1;
    } else {
        if (w->sigma != 1 && w->sigma != -1) {
            return 0;
        }
        d->sigma = w->sigma;
    }
    d->x = w->x;
    return 1;
}

/* (x, sigma) made canonical: an extreme rises. |x| <= M is the caller's. */
static void digit(uint32_t m, int32_t x, int8_t sigma, wave_digit *d)
{
    d->x = x;
    d->sigma = (int8_t)((x == (int32_t)m || x == -(int32_t)m) ? 1 : sigma);
}

static void put(frc_wave_t *out, const wave_digit *d)
{
    out->x = d->x;
    out->sigma = d->sigma;
}

/* The phase of a canonical digit, 0 .. 4M-1. Rising x in -M..M gives -M..M,
 * falling x in (-M, M) gives (M, 3M); a negative one is lifted by 4M. */
static uint32_t phase_of(uint32_t m, const wave_digit *d)
{
    int64_t p = (d->sigma > 0) ? (int64_t)d->x : 2 * (int64_t)m - (int64_t)d->x;

    if (p < 0) {
        p += 4 * (int64_t)m;
    }
    return (uint32_t)p; /* 0 <= p < 4M < 2^32 */
}

/* Any whole number taken mod 4M (C's % truncates: lift a negative rest). */
static uint32_t phase_mod(uint32_t m, int64_t phase)
{
    int64_t q = 4 * (int64_t)m;
    int64_t r;

    if (q <= 0) { /* never: every caller checked m >= 1; the check spares a trap (AVR) */
        return 0;
    }
    r = phase % q;

    if (r < 0) {
        r += q;
    }
    return (uint32_t)r;
}

/* The digit at phase p, 0 <= p < 4M (S17.1). */
static void at_phase(uint32_t m, uint32_t p, wave_digit *d)
{
    if (p <= m) {
        d->x = (int32_t)p; /* p <= M < 2^30 */
        d->sigma = 1;
    } else if (p < 3u * m) {
        d->x = (int32_t)(2 * (int64_t)m - (int64_t)p); /* in (-M, M) */
        d->sigma = -1;
    } else {
        d->x = (int32_t)((int64_t)p - 4 * (int64_t)m); /* in [-M, 0) */
        d->sigma = 1;
    }
}

/* put(out, the digit at phase p) */
static void put_at_phase(frc_wave_t *out, uint32_t m, uint32_t p)
{
    wave_digit d;

    at_phase(m, p, &d);
    put(out, &d);
}

/* -2M < signed <= 2M */
static int32_t signed_of(uint32_t m, uint32_t p)
{
    return (p > 2u * m) ? (int32_t)((int64_t)p - 4 * (int64_t)m) : (int32_t)p;
}

/* R(y, sigma), |y| <= 2M, sigma +-1 (S17.2). The reflected amplitude is in
 * [0, M) over the peak and (-M, 0] under the valley: never an extreme. */
static void reflect(uint32_t m, int32_t y, int8_t sigma, wave_digit *d, uint8_t *bounce)
{
    int32_t mm = (int32_t)m;

    if (y > mm) {
        d->x = 2 * mm - y; /* 2M <= 2^31 - 2 */
        d->sigma = (int8_t)-sigma;
        *bounce = (uint8_t)FRC_BOUNCE_CREST;
    } else if (y < -mm) {
        d->x = -2 * mm - y;
        d->sigma = (int8_t)-sigma;
        *bounce = (uint8_t)FRC_BOUNCE_TROUGH;
    } else if (y == mm || y == -mm) {
        d->x = y;
        d->sigma = 1;
        *bounce = (uint8_t)FRC_BOUNCE_TOUCH;
    } else {
        d->x = y;
        d->sigma = sigma;
        *bounce = (uint8_t)FRC_BOUNCE_NONE;
    }
}

/* The working of W1 (+) W2 on canonical digits. */
typedef struct {
    wave_digit out;
    int32_t raw;
    int8_t raw_sigma;
    uint8_t rule;
    uint8_t bounce;
} sum_working;

static void add_digits(uint32_t m, const wave_digit *a, const wave_digit *b, sum_working *s)
{
    int8_t sign = (int8_t)(a->sigma * b->sigma);
    /* |s1 x1 + s2 x2| <= 2M < 2^31: the product by +-1 stays in int32_t */
    int32_t y = sign * (a->sigma * a->x + b->sigma * b->x);

    s->rule = (uint8_t)((a->sigma > 0 && b->sigma > 0) ? 1 : (a->sigma != b->sigma) ? 2 : 3);
    s->raw = y;
    s->raw_sigma = sign;
    reflect(m, y, sign, &s->out, &s->bounce);
}

/* (-)d into `out` (S17.3); |x| <= M, so -x does not overflow */
static void negated(uint32_t m, const wave_digit *d, wave_digit *out)
{
    digit(m, -d->x, d->sigma, out);
}

static void put_sum(frc_wave_sum_t *out, const sum_working *s, const wave_digit *addend)
{
    put(&out->out, &s->out);
    put(&out->addend, addend);
    out->raw = s->raw;
    out->raw_sigma = s->raw_sigma;
    out->rule = s->rule;
    out->bounce = s->bounce;
}

frc_status_t frc_wave_phase(uint32_t m, const frc_wave_t *w, uint32_t *phase)
{
    wave_digit d;

    if (!extreme_ok(m) || phase == NULL || !take(m, w, &d)) {
        return FRC_ERR_ARG;
    }
    *phase = phase_of(m, &d);
    return FRC_OK;
}

frc_status_t frc_wave_at_phase(uint32_t m, int64_t phase, frc_wave_t *out)
{
    if (!extreme_ok(m) || out == NULL) {
        return FRC_ERR_ARG;
    }
    put_at_phase(out, m, phase_mod(m, phase));
    return FRC_OK;
}

frc_status_t frc_wave_signed_phase(uint32_t m, int64_t phase, int32_t *out)
{
    if (!extreme_ok(m) || out == NULL) {
        return FRC_ERR_ARG;
    }
    *out = signed_of(m, phase_mod(m, phase));
    return FRC_OK;
}

frc_status_t frc_wave_reflect(uint32_t m, int32_t raw, int sigma, frc_wave_t *out, frc_bounce_t *bounce)
{
    uint8_t how;
    wave_digit d;

    if (!extreme_ok(m) || out == NULL || (sigma != 1 && sigma != -1)
        || raw > 2 * (int32_t)m || raw < -2 * (int32_t)m) {
        return FRC_ERR_ARG;
    }
    reflect(m, raw, (int8_t)sigma, &d, &how);
    put(out, &d);
    if (bounce != NULL) {
        *bounce = (frc_bounce_t)how;
    }
    return FRC_OK;
}

frc_status_t frc_wave_negate(uint32_t m, const frc_wave_t *w, frc_wave_t *out)
{
    wave_digit d;
    wave_digit n;

    if (!extreme_ok(m) || out == NULL || !take(m, w, &d)) {
        return FRC_ERR_ARG;
    }
    negated(m, &d, &n);
    put(out, &n);
    return FRC_OK;
}

frc_status_t frc_wave_add(uint32_t m, const frc_wave_t *a, const frc_wave_t *b, frc_wave_sum_t *out)
{
    wave_digit da;
    wave_digit db;
    sum_working s;

    if (!extreme_ok(m) || out == NULL || !take(m, a, &da) || !take(m, b, &db)) {
        return FRC_ERR_ARG;
    }
    add_digits(m, &da, &db, &s);
    put_sum(out, &s, &db);
    return FRC_OK;
}

frc_status_t frc_wave_subtract(uint32_t m, const frc_wave_t *a, const frc_wave_t *b, frc_wave_sum_t *out)
{
    wave_digit da;
    wave_digit db;
    wave_digit nb;
    sum_working s;

    if (!extreme_ok(m) || out == NULL || !take(m, a, &da) || !take(m, b, &db)) {
        return FRC_ERR_ARG;
    }
    negated(m, &db, &nb);
    add_digits(m, &da, &nb, &s);
    put_sum(out, &s, &nb);
    return FRC_OK;
}

frc_status_t frc_wave_interfere(uint32_t m, const frc_wave_t *a, const frc_wave_t *b, frc_wave_interference_t *out)
{
    wave_digit da;
    wave_digit db;
    wave_digit one;
    wave_digit low;
    int32_t mm = (int32_t)m;
    int32_t sum;
    int32_t v1;
    int32_t v2;
    int32_t net;
    int8_t sigma;
    int8_t carry;
    uint8_t how;

    if (!extreme_ok(m) || out == NULL || !take(m, a, &da) || !take(m, b, &db)) {
        return FRC_ERR_ARG;
    }
    sum = da.x + db.x; /* |sum| <= 2M < 2^31 */
    /* v = sigma (M - |x|): 0 at an extreme, M at a node */
    v1 = da.sigma * (mm - (da.x < 0 ? -da.x : da.x));
    v2 = db.sigma * (mm - (db.x < 0 ? -db.x : db.x));
    net = v1 + v2;
    sigma = (int8_t)((net > 0) ? 1 : (net < 0) ? -1 : da.sigma);
    reflect(m, sum, sigma, &one, &how);
    carry = (int8_t)((sum > mm) ? 1 : (sum < -mm) ? -1 : 0);
    /* sum - carry (2M + 1) is in -M..M: balanced base 2M + 1 */
    digit(m, (int32_t)((int64_t)sum - (int64_t)carry * (2 * (int64_t)m + 1)), sigma, &low);

    put(&out->out, &one);
    put(&out->low, &low);
    out->sum = sum;
    out->velocity[0] = v1;
    out->velocity[1] = v2;
    out->net = net;
    out->sigma = sigma;
    out->carry = carry;
    out->bounce = how;
    return FRC_OK;
}

frc_status_t frc_wave_scale(uint32_t m, const frc_wave_t *a, const frc_wave_t *b, frc_wave_scale_t *out)
{
    wave_digit da;
    wave_digit db;
    uint32_t factor;
    int32_t times;
    int64_t product;
    uint32_t phase;

    if (!extreme_ok(m) || out == NULL || !take(m, a, &da) || !take(m, b, &db)) {
        return FRC_ERR_ARG;
    }
    factor = phase_of(m, &da);
    times = signed_of(m, phase_of(m, &db));
    /* |factor * times| <= (2^32 - 5)(2^31 - 2) < 2^63 */
    product = (int64_t)factor * (int64_t)times;
    phase = phase_mod(m, product);

    put_at_phase(&out->out, m, phase);
    out->product = product;
    out->phase = phase;
    out->factor = factor;
    out->times = times;
    return FRC_OK;
}

frc_status_t frc_wave_pair(uint32_t m, const frc_wave_t *a, const frc_wave_t *b, frc_wave_pair_t *out)
{
    wave_digit da;
    wave_digit db;
    wave_digit turned;
    sum_working beat;
    sum_working carrier;
    sum_working back;
    uint32_t half;

    if (!extreme_ok(m) || out == NULL || !take(m, a, &da) || !take(m, b, &db)) {
        return FRC_ERR_ARG;
    }
    negated(m, &db, &turned);
    add_digits(m, &da, &turned, &beat);
    add_digits(m, &da, &db, &carrier);
    put(&out->beat, &beat.out);
    put(&out->carrier, &carrier.out);

    /* beat (+) carrier has phase 2 phase(W1) mod 4M, an even number below 4M,
     * so its half is below 2M and half a wave on is below 4M */
    add_digits(m, &beat.out, &carrier.out, &back);
    half = phase_of(m, &back.out) / 2u;
    put_at_phase(&out->first[0], m, half);
    put_at_phase(&out->first[1], m, half + 2u * m);

    /* carrier (-) beat: 2 phase(W2) */
    negated(m, &beat.out, &turned);
    add_digits(m, &carrier.out, &turned, &back);
    half = phase_of(m, &back.out) / 2u;
    put_at_phase(&out->second[0], m, half);
    put_at_phase(&out->second[1], m, half + 2u * m);
    return FRC_OK;
}

int frc_format_wave(uint32_t m, const frc_wave_t *w, char *buf, size_t size)
{
    frc_i_text_t t;
    wave_digit d;

    if (!extreme_ok(m) || !take(m, w, &d)) {
        return frc_i_text_error(buf, size, FRC_ERR_ARG);
    }
    frc_i_text_init(&t, buf, size);
    if (d.x < 0) {
        frc_i_text_cp(&t, FRC_I_CP_MINUS);
    }
    /* |x| <= M < 2^30: -x does not overflow */
    frc_i_text_u64_grouped(&t, (uint64_t)(d.x < 0 ? -d.x : d.x));
    if (d.sigma < 0) {
        frc_i_text_cp(&t, FRC_I_CP_DOT_ABOVE);
    }
    return frc_i_text_finish(&t);
}

/* White space a reader skips: ASCII, and the spaces the core writes. */
static int is_space(uint32_t cp)
{
    return cp == 0x20u || (cp >= 0x09u && cp <= 0x0Du) || cp == 0x00A0u || cp == 0x2009u || cp == FRC_I_CP_NNBSP;
}

frc_status_t frc_parse_wave(uint32_t m, const char *text, frc_wave_t *out, int *dot_dropped)
{
    uint64_t magnitude = 0;
    int digits = 0;
    int signed_ = 0;
    int negative = 0;
    int dotted = 0;
    int extreme;
    uint32_t cp;
    wave_digit d;

    if (!extreme_ok(m) || text == NULL || out == NULL) {
        return FRC_ERR_ARG;
    }
    while (*text != '\0') {
        text += frc_i_utf8_decode(text, &cp);
        if (is_space(cp)) {
            continue;
        }
        if (dotted) {
            return FRC_ERR_PARSE; /* only white space after the dot */
        }
        if (cp >= (uint32_t)'0' && cp <= (uint32_t)'9') {
            digits = 1;
            /* stop growing once past M (< 2^30): M * 10 + 9 < 2^34 fits */
            if (magnitude <= (uint64_t)m) {
                magnitude = magnitude * 10u + (uint64_t)(cp - (uint32_t)'0');
            }
        } else if (!digits && !signed_ && (cp == (uint32_t)'+' || cp == (uint32_t)'-' || cp == FRC_I_CP_MINUS)) {
            signed_ = 1;
            negative = (cp != (uint32_t)'+');
        } else if (digits && (cp == (uint32_t)'^' || cp == (uint32_t)'.' || cp == FRC_I_CP_DOT_ABOVE
                              || cp == CP_SPACING_DOT_ABOVE)) {
            dotted = 1;
        } else {
            return FRC_ERR_PARSE;
        }
    }
    if (!digits) {
        return FRC_ERR_PARSE;
    }
    if (magnitude > (uint64_t)m) {
        return FRC_ERR_RANGE;
    }
    extreme = (magnitude == (uint64_t)m);
    /* magnitude <= M < 2^30 */
    digit(m, negative ? -(int32_t)magnitude : (int32_t)magnitude, (int8_t)(dotted ? -1 : 1), &d);
    put(out, &d);
    if (dot_dropped != NULL) {
        *dot_dropped = dotted && extreme;
    }
    return FRC_OK;
}
