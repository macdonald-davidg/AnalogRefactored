/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* GEQ-3 / -5 / -7 / -10: graphic EQs with a clean Level and an Analog/Accurate switch, for the GP-200 EQ
 * slot. Our own code. Band layout and the reasons for it. Build with -DGEQ_BANDS=3, 5, 7 or 10.
 *
 * Knobs (DSP index order): one gain per band (-15..+15 dB; GEQ-5V -12..+12), Level (-15..+15 dB, clean gain after the EQ),
 * Mode (0 = Analog, 1 = Accurate) and, for 3/5/7 bands, Low Str (30..110 Hz: the lowest open string's
 * fundamental; the low bands follow it).
 *   Analog:   each slider sets its own band's peak gain.
 *   Accurate: the band gains are solved jointly so the summed response at each band's control frequency equals
 *             its slider (same filters, gains corrected for the overlap). Exact for any
 *             setting the filters can reach; when neighbouring sliders ask for opposite extremes the solve is
 *             clamped at +-24 dB per band and the result is the nearest it gets.
 ctl(params, word): called on bind and on every preset apply, with the chain stopped. Full recompute (the
 *       accurate solve runs to the end) and the filter state is cleared, as the stock EQs do.
 *   proc(buf, n, params, ...): a knob move only writes the live float and does NOT call ctl, so proc compares
 *       the live params with the last ones it saw at the start of every block and recomputes on a change.
 *       Analog: all coefficients at once (~1.5k instructions). Accurate: one solver step per block (warm start,
 *       ACC_STEPS steps), so a knob move costs at most one step per block instead of a long block.
 *   Params are clamped here (the firmware stores whatever the knob or a host sends). */
#include <stddef.h>
#include "../sdk/eq.h"

#define FS 44100.0f
#define PK 0          /* peaking */
#define LS 1          /* low shelf */
#define HS 2          /* high shelf */
#define ACC_STEPS 6
#define G_MAX 24.0f   /* accurate-mode clamp per band, dB */

/* f > 0: fixed Hz; f < 0: -f times the Low Str frequency. */
#if defined(GEQ_V5)
/* GEQ-5V. The real unit's band shapes are not
 * published: here five peaking bands, Q 0.87 (1.6-octave spacing). Fixed bands, no Low Str. Build with
 * -DGEQ_BANDS=5 -DGEQ_V5. */
#define NB 5
#define HAS_LOW 0
#define GEQ_SMAX 12.0f
static const uint8_t k_type[NB] = { PK, PK, PK, PK, PK };
static const float k_f[NB] = { 80.0f, 240.0f, 750.0f, 2200.0f, 6600.0f };
static const float k_q[NB] = { 0.87f, 0.87f, 0.87f, 0.87f, 0.87f };
#elif GEQ_BANDS == 3
#define NB 3
#define HAS_LOW 1
static const uint8_t k_type[NB] = { LS, PK, HS };
static const float k_f[NB] = { -2.0f, 750.0f, 3200.0f };
static const float k_q[NB] = { 0.0f, 0.7f, 0.0f };
#elif GEQ_BANDS == 5
#define NB 5
#define HAS_LOW 1
static const uint8_t k_type[NB] = { LS, PK, PK, PK, HS };
static const float k_f[NB] = { -2.0f, 300.0f, 800.0f, 2500.0f, 6000.0f };
static const float k_q[NB] = { 0.0f, 1.0f, 1.0f, 1.0f, 0.0f };
#elif GEQ_BANDS == 7
#define NB 7
#define HAS_LOW 1
static const uint8_t k_type[NB] = { PK, PK, PK, PK, PK, PK, HS };
static const float k_f[NB] = { -1.0f, -2.0f, 300.0f, 750.0f, 1600.0f, 3200.0f, 6400.0f };
static const float k_q[NB] = { 1.41f, 1.41f, 1.41f, 1.41f, 1.41f, 1.41f, 0.0f };
#elif GEQ_BANDS == 10
#define NB 10
#define HAS_LOW 0
static const uint8_t k_type[NB] = { PK, PK, PK, PK, PK, PK, PK, PK, PK, HS };
static const float k_f[NB] = { 41.2f, 61.7f, 82.4f, 125.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f };
static const float k_q[NB] = { 2.0f, 2.0f, 2.0f, 1.41f, 1.41f, 1.41f, 1.41f, 1.41f, 1.41f, 0.0f };
#else
#error "GEQ_BANDS must be 3, 5, 7 or 10"
#endif

#ifndef GEQ_SMAX
#define GEQ_SMAX 15.0f    /* slider range, dB */
#endif
#define P_LEVEL NB
#define P_MODE (NB + 1)
#define P_LOW (NB + 2)
#define NP (NB + 2 + HAS_LOW)

static struct {
    float p[NP];              /* live params as last seen (compared bit for bit) */
    float tf[NB], tc[NB];     /* tan(pi f/fs) at each band's f0 and at its control frequency */
    float lu[NB][NB];         /* LU factors (partial pivoting) of J: J[i][j] = dB of band j at 1 dB, at point i */
    uint8_t piv[NB];
    int32_t steps;            /* accurate-mode steps still to run */
    float g[NB];              /* band gains in use, dB */
    dsp_biquad k[NB];
    dsp_tdf2 z[2][NB];
    float level;              /* linear clean gain in use */
} S;

/*offsets of the state fields in S. */
__attribute__((used)) const uint16_t eq_layout[6] = { offsetof(__typeof__(S), k), offsetof(__typeof__(S), z),
    offsetof(__typeof__(S), level), offsetof(__typeof__(S), g), offsetof(__typeof__(S), steps), sizeof(S) };

static void clear_state(void)
{
    for (int ch = 0; ch < 2; ch++)
        for (int b = 0; b < NB; b++) {
            S.z[ch][b].z1 = 0.0f;
            S.z[ch][b].z2 = 0.0f;
        }
}

static float clampf(float x, float lo, float hi)
{
    if (!(x >= lo))           /* also catches NaN */
        return lo;
    return x > hi ? hi : x;
}

static float band_f0(int b, float low)
{
    return k_f[b] > 0.0f ? k_f[b] : -k_f[b] * low;
}

static void design(int b, float low, float db)
{
    float f0 = band_f0(b, low);
    if (k_type[b] == PK)
        dsp_peaking(&S.k[b], f0, k_q[b], db, FS);
    else
        dsp_shelf(&S.k[b], f0, db, FS, k_type[b] == HS);
}

/* dB of band j (gain A = 10^(db/40)) at band i's control frequency. */
static float resp(int i, int j, float A)
{
    float om = S.tc[i] / S.tf[j];
    return k_type[j] == PK ? eq_peak_db(om, k_q[j], A) : eq_shelf_db(om, A, k_type[j] == HS);
}

/* Band frequencies changed (bind, or Low Str moved): tangents, J and its LU factors. */
static void setup(float low)
{
    for (int b = 0; b < NB; b++) {
        float f0 = band_f0(b, low);
        float fc = k_type[b] == PK ? f0 : (k_type[b] == LS ? 0.5f * f0 : 2.0f * f0);
        if (fc > 18000.0f)
            fc = 18000.0f;
        S.tf[b] = eq_tan_half(f0, FS);
        S.tc[b] = eq_tan_half(fc, FS);
    }
    float A1 = dsp_db_to_A(1.0f);
    for (int i = 0; i < NB; i++)
        for (int j = 0; j < NB; j++)
            S.lu[i][j] = resp(i, j, A1);
    for (int c = 0; c < NB; c++) {
        int p = c;
        for (int r = c + 1; r < NB; r++) {
            float a = S.lu[r][c] < 0.0f ? -S.lu[r][c] : S.lu[r][c];
            float m = S.lu[p][c] < 0.0f ? -S.lu[p][c] : S.lu[p][c];
            if (a > m)
                p = r;
        }
        S.piv[c] = (uint8_t)p;
        if (p != c)
            for (int j = 0; j < NB; j++) {
                float t = S.lu[c][j];
                S.lu[c][j] = S.lu[p][j];
                S.lu[p][j] = t;
            }
        float inv = 1.0f / S.lu[c][c];
        for (int r = c + 1; r < NB; r++) {
            float f = S.lu[r][c] * inv;
            S.lu[r][c] = f;
            for (int j = c + 1; j < NB; j++)
                S.lu[r][j] -= f * S.lu[c][j];
        }
    }
}

/* One Newton step with the 1 dB Jacobian: g += J^-1 (target - achieved(g)), clamped; then the coefficients. */
static void step(const float *tgt, float low)
{
    float A[NB], r[NB];
    for (int j = 0; j < NB; j++)
        A[j] = dsp_db_to_A(S.g[j]);
    for (int i = 0; i < NB; i++) {
        float a = 0.0f;
        for (int j = 0; j < NB; j++)
            a += resp(i, j, A[j]);
        r[i] = tgt[i] - a;
    }
    for (int c = 0; c < NB; c++) {            /* apply the row swaps, forward, back substitution */
        int p = S.piv[c];
        if (p != c) {
            float t = r[c];
            r[c] = r[p];
            r[p] = t;
        }
        for (int i = c + 1; i < NB; i++)
            r[i] -= S.lu[i][c] * r[c];
    }
    for (int i = NB - 1; i >= 0; i--) {
        float s = r[i];
        for (int j = i + 1; j < NB; j++)
            s -= S.lu[i][j] * r[j];
        r[i] = s / S.lu[i][i];
    }
    for (int j = 0; j < NB; j++) {
        S.g[j] = clampf(S.g[j] + r[j], -G_MAX, G_MAX);
        design(j, low, S.g[j]);
    }
}

/* full = 1 (ctl): everything now. full = 0 (proc): recompute what changed, at most one solver step. */
static void update(const float *params, int full)
{
    int changed = full, fchanged = full;
    for (int i = 0; i < NP; i++)
        if (dsp_bits(params[i]) != dsp_bits(S.p[i])) {
            changed = 1;
#if HAS_LOW
            if (i == P_LOW)
                fchanged = 1;
#endif
        }
    float tgt[NB];
    for (int b = 0; b < NB; b++)
        tgt[b] = clampf(params[b], -GEQ_SMAX, GEQ_SMAX);
#if HAS_LOW
    float low = clampf(params[P_LOW], 30.0f, 110.0f);
#else
    float low = 0.0f;
#endif
    int accurate = params[P_MODE] >= 0.5f;
    if (changed) {
        for (int i = 0; i < NP; i++)
            S.p[i] = params[i];
        if (fchanged)
            setup(low);
        if (!accurate) {
            for (int b = 0; b < NB; b++) {
                S.g[b] = tgt[b];
                design(b, low, tgt[b]);
            }
            S.steps = 0;
            return;
        }
        if (full)
            for (int b = 0; b < NB; b++)
                S.g[b] = tgt[b];
        S.steps = ACC_STEPS;
    }
    if (!accurate)
        return;
    if (full) {
        while (S.steps > 0) {
            step(tgt, low);
            S.steps--;
        }
    } else if (S.steps > 0) {
        step(tgt, low);
        S.steps--;
    }
}

static float level_of(const float *params)
{
    return dsp_exp2(clampf(params[P_LEVEL], -15.0f, 15.0f) * 0.166096404744368f);   /* 10^(dB/20) */
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    update(params, 1);
    S.level = level_of(params);
    clear_state();
}

#define DO_PRAGMA(x) _Pragma(#x)
#define UNROLL(n) DO_PRAGMA(GCC unroll n)

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key,
          const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0)
        return;
    /* State check first: non-finite or absurd values (another module's use of this RAM, upstream NaN) are
     * cleared before they reach the output. Normal state stays far below 1e6. */
    int bad = 0;
    for (int ch = 0; ch < 2; ch++)
        for (int b = 0; b < NB; b++)
            bad |= !(S.z[ch][b].z1 < 1e6f && S.z[ch][b].z1 > -1e6f && S.z[ch][b].z2 < 1e6f &&
                     S.z[ch][b].z2 > -1e6f);
    if (bad)
        clear_state();
    update(params, 0);
    dsp_biquad k[NB];
    dsp_tdf2 zl[NB], zr[NB];
    for (int b = 0; b < NB; b++) {
        k[b] = S.k[b];
        zl[b] = S.z[0][b];
        zr[b] = S.z[1][b];
    }
    float target = level_of(params);
    float g = S.level;
    float inc = (target - g) / (float)n;
    for (uint32_t i = 0; i < n; i++) {
        g += inc;
        float xl = buf[2 * i], xr = buf[2 * i + 1];
        UNROLL(NB)
        for (int b = 0; b < NB; b++) {
            xl = dsp_tdf2_run(&k[b], &zl[b], xl);
            xr = dsp_tdf2_run(&k[b], &zr[b], xr);
        }
        buf[2 * i] = xl * g;
        buf[2 * i + 1] = xr * g;
    }
    for (int b = 0; b < NB; b++) {
        S.z[0][b] = zl[b];
        S.z[1][b] = zr[b];
    }
    S.level = target;
}
