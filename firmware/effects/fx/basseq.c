/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Two equalisers of the EQ slot, stereo, our own design.
 * -D BASS: a graphic one with its bands where a bass lives: 31, 62, 125, 250, 500 Hz, 1, 2.5 and 6.3 kHz (the last a shelf), +-15 dB, and a low cut under it, so that a lift at 31 Hz does not move
 *   the speaker for nothing.
 * -D CUTS: nothing but a low and a high cut, each 12, 24 or 48 dB per octave without a hump, and with a hump at will (Bump): what a mixing desk calls filters. */
#include "../sdk/fx.h"
#include "../sdk/eq.h"
#ifdef BASS
enum { P_B0, P_CUT = 8, P_LEVEL, NK };
#define ST_ 9
#define GLIDE 0.08f
#define TOP 6.0f
#else
enum { P_LOW, P_HIGH, P_LSL, P_HSL, P_LBUMP, P_HBUMP, P_MIX, P_LEVEL, NK };
#define ST_ 8
#define GLIDE 0.2f
#define TOP 16.0f
#endif
static struct { float z[2][ST_][2], lv, mx; } ST;
static struct { float at[NK], p[NK]; bq_t k[ST_]; int clean, on, turn; } S;

static void design(void)
{
    const float *p = S.at;
#ifdef BASS
    static const float hz[8] = { 31.0f, 62.0f, 125.0f, 250.0f, 500.0f, 1000.0f, 2500.0f, 6300.0f }, q[7] = { 1.1f, 1.41f, 1.41f, 1.41f, 1.41f, 1.2f, 1.0f };
    for (int b = 0; b < 7; b++)
        bq_peak(&S.k[b], hz[b], q[b], p[b], FS);
    dsp_biquad s;
    dsp_shelf(&s, hz[7] * 0.7f, p[7], FS, 1);
    S.k[7].b0 = s.b0, S.k[7].b1 = s.b1, S.k[7].b2 = s.b2, S.k[7].a1 = s.a1, S.k[7].a2 = s.a2;
    bq_high(&S.k[8], p[P_CUT], 0.70710678f, FS);
    S.on = p[P_CUT] > 10.5f ? 0x1ff : 0xff;
#else
    static const float q48[4] = { 0.50979558f, 0.60134489f, 0.89997622f, 2.5629154f }, q24[2] = { 0.5411961f, 1.3065630f };
    S.on = 0;
    for (int e = 0; e < 2; e++) {
        int sl = (int)(p[P_LSL + e] + 0.5f), m = 1 << sl;
        float bump = dsp_exp2(p[P_LBUMP + e] * 0.02f), f = p[P_LOW + e];
        if (e ? f > 19500.0f : f < 20.5f)
            continue;
        for (int i = 0; i < m; i++) {
            float q = (sl == 0 ? 0.70710678f : sl == 1 ? q24[i] : q48[i]) * (i == m - 1 ? bump : 1.0f);
            if (e)
                bq_low(&S.k[4 + i], f, q, FS);
            else
                bq_high(&S.k[i], f, q, FS);
            S.on |= 1 << (4 * e + i);
        }
    }
#endif
}
static void aim(const float *p, float *q)
{
#ifdef BASS
    for (int i = 0; i < 8; i++)
        q[i] = clampf(p[i], -15.0f, 15.0f);
    q[P_CUT] = clampf(p[P_CUT], 10.0f, 120.0f), q[P_LEVEL] = db2lin(clampf(p[P_LEVEL], -15.0f, 15.0f));
#else
    q[P_LOW] = clampf(p[P_LOW], 20.0f, 1000.0f), q[P_HIGH] = clampf(p[P_HIGH], 500.0f, 20000.0f), q[P_LSL] = clampf(p[P_LSL], 0.0f, 2.0f), q[P_HSL] = clampf(p[P_HSL], 0.0f, 2.0f);
    q[P_LBUMP] = clampf(p[P_LBUMP], 0.0f, 100.0f), q[P_HBUMP] = clampf(p[P_HBUMP], 0.0f, 100.0f), q[P_MIX] = k01(p[P_MIX]), q[P_LEVEL] = db2lin(clampf(p[P_LEVEL], -15.0f, 15.0f));
#endif
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, S.at);
    for (int i = 0; i < NK; i++)
        S.p[i] = S.at[i];
    ST.lv = S.at[P_LEVEL], ST.mx = 1.0f;
#ifndef BASS
    ST.mx = S.at[P_MIX];
#endif
    design();
    S.clean = 1, S.turn = 0;
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            ctl(params, 0);
        return;
    }
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f)) {
        ctl(params, 0);
        S.clean = 0;
    }
    aim(params, S.p);
    int moved = 0;
    float d0 = 1.0f, d1 = 0.0f;                                     /* another number of filters: the sound goes over to the untouched one, they start from nothing, and back */
    const int now = S.turn;
    S.turn = 0;
    for (int i = 0; i < NK; i++) {                                  /* the knobs glide, a share of the way in each block; a slope changes at once */
        float d = S.p[i] - S.at[i], e = S.p[i] < 0.0f ? -S.p[i] : S.p[i];
        if (d == 0.0f)
            continue;
#ifndef BASS
        if (i == P_LSL || i == P_HSL) {
            S.turn = !now;
            if (now)
                S.at[i] = S.p[i], moved = 1;
            continue;
        }
#endif
        moved = 1, S.at[i] = (d < 0.0f ? -d : d) < 0.001f * e + 0.001f ? S.p[i] : MA(GLIDE, d, S.at[i]);
    }
    float x[2][N];
    if (now)
        zero(&ST.z[0][0][0], 4 * ST_), d0 = 0.0f, d1 = 1.0f / N;
    else if (S.turn)
        d1 = -1.0f / N;
    if (moved)
        design();
    for (int c = 0; c < 2; c++) {
        float *restrict y = x[c];
        for (int i = 0; i < N; i++)
            y[i] = clampf(buf[2 * i + c], -TOP, TOP);
        for (int b = 0; b < ST_; b++) {
            if (!(S.on >> b & 1)) {
                ST.z[c][b][0] = ST.z[c][b][1] = 0.0f;
                continue;
            }
            if (b + 1 < ST_ && S.on >> (b + 1) & 1)
                bq_two(&S.k[b], ST.z[c][b], &S.k[b + 1], ST.z[c][b + 1], y, N), b++;
            else
                bq_block(&S.k[b], ST.z[c][b], y, N);
        }
    }
    float lv = ST.lv, dl = (S.at[P_LEVEL] - lv) * (1.0f / N), mx = ST.mx, dm = 0.0f;
#ifndef BASS
    dm = (S.at[P_MIX] - mx) * (1.0f / N);
#endif
    for (int i = 0; i < N; i++) {
        float l = buf[2 * i], r = buf[2 * i + 1], g = mx * d0;
        buf[2 * i] = lv * MA(g, x[0][i] - l, l), buf[2 * i + 1] = lv * MA(g, x[1][i] - r, r);
        lv += dl, mx += dm, d0 += d1;
    }
    ST.lv = lv, ST.mx = mx;
}
