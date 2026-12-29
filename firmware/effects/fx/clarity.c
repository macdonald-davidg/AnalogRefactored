/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*The state variable filter with its input and the mixer's own corner is one filter per band (sonic.h, written by
 * sonic.py); the three pots are resistors in front of the mixer: 10 k (15 k in the middle) and up to 50 k. */
#include "../sdk/fx.h"
#include "clarity.h"
enum { P_PROC, P_CONT, P_MID, P_HF, P_LF, P_LEVEL, NK };
static struct { float z[3][2 * NB], par[3]; } ST;
static struct { int clean, sel; float gate; } S;

static void aim(const float *p, float *q)
{
    float l = 0.2f * clampf(p[P_LEVEL], 0.0f, 100.0f);              /* 10 k was in the filters */
    q[0] = l / (60.0f - 0.5f * clampf(p[P_PROC], 0.0f, 100.0f));
    q[1] = l / (65.0f - 0.5f * clampf(p[P_MID], 0.0f, 100.0f));
    q[2] = l / (60.0f - 0.5f * clampf(p[P_CONT], 0.0f, 100.0f));
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    S.clean = 1, S.sel = -1, S.gate = 1.0f;
}
INL int sw(float x) { return (int)(clampf(x, 0.0f, 2.0f) + 0.5f); }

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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, 0);
    S.clean = 0;
    int want = 3 * sw(params[P_HF]) + sw(params[P_LF]);
    if (S.sel < 0)
        S.sel = want;
    if (want != S.sel && S.gate <= 0.0f) {                          /* a switch: down in twelve blocks, up in twelve */
        zero(ST.z[0], 6 * NB);
        S.sel = want;
    }
    float e = S.gate, to = want != S.sel ? (e > 0.08f ? e - 0.08f : 0.0f) : (e < 0.92f ? e + 0.08f : 1.0f), de = (to - e) * (1.0f / N), q[3];
    S.gate = to;
    static float x[N], y[N];
    aim(params, q);
    for (int i = 0; i < N; i++)
        y[i] = 0.0f;
    for (int b = 0; b < 3; b++) {
        const bq_t *k = BAND[S.sel / 3][S.sel % 3][b];
        float g = ST.par[b], d = 0.2f * (q[b] - g) * (1.0f / N);
        for (int i = 0; i < N; i++)
            x[i] = clampf(buf[2 * i], -8.0f, 8.0f);
        for (int j = 0; j < NB; j++)
            bq_block(k + j, ST.z[b] + 2 * j, x, N);
        for (int i = 0; i < N; i++)
            y[i] = MA(g, x[i], y[i]), g += d;
        ST.par[b] = g;
    }
    for (int i = 0; i < N; i++, e += de)
        buf[2 * i] = buf[2 * i + 1] = e * y[i];
}
