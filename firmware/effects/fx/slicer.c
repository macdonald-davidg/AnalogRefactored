/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Slicer (MOD slot): cuts the sound into 16 steps in time; patterns as bit masks, soft edges, every second open step to the other side with Pan, and a duller sound in the
 * closed steps instead of silence with Floor. Rate is the length of one step. Our own design. */
#include "../sdk/fx.h"
enum { P_RATE, P_PATT, P_DEPTH, P_LEN, P_EDGE, P_PAN, P_SWING, P_FILT, P_LEVEL, P_SYNC, NK };
static struct { float g[2], c, lp[2], lv, par[2]; } ST;
static struct { float t; int step, side, clean; } S;
static const uint16_t patt[16] = { 0x5555, 0x3333, 0x1111, 0xffff, 0x7777, 0x5b6d, 0x9249, 0x2492 | 0x1, 0x1249 | 0x8000, 0x5d5d, 0x4911, 0xb6db, 0x0f35, 0x9999, 0x36d5, 0x8421 };
static void start(const float *p)
{
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    ST.g[0] = ST.g[1] = ST.c = 1.0f, ST.lv = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f), ST.par[0] = k01(p[P_DEPTH]), ST.par[1] = k01(p[P_FILT]);
    S.t = 0.0f, S.step = 0, S.side = 0, S.clean = 1;
}
void ctl(const float *params, const uint32_t *word) { (void)word; start(params); }
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            start(params);
        return;
    }
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        start(params);
    S.clean = 0;
    float ms = params[P_SYNC] >= 0.5f ? note_ms(params[P_RATE], *beat) : 1000.0f / clampf(params[P_RATE], 0.5f, 30.0f), sw = 0.5f * k01(params[P_SWING]);
    int pt = (int)(clampf(params[P_PATT], 1.0f, 16.0f) + 0.5f) - 1;
    float full = clampf(ms, 25.0f, 4000.0f) * (FS * 0.001f), len = full * (S.step & 1 ? 1.0f - sw : 1.0f + sw), on = clampf(params[P_LEN], 5.0f, 100.0f) * 0.01f;
    float e = sec_pole(0.0006f + 0.03f * k01(params[P_EDGE]), 1.0f / FS), dep = ST.par[0], dd = (k01(params[P_DEPTH]) - dep) * (0.2f / N), fl = ST.par[1], df = (k01(params[P_FILT]) - fl) * (0.2f / N), pan = k01(params[P_PAN]), lv = ST.lv, dl = (0.02f * clampf(params[P_LEVEL], 0.0f, 100.0f) - lv) * (0.2f / N);
    float g0 = ST.g[0], g1 = ST.g[1], l0 = ST.lp[0], l1 = ST.lp[1], t = clampf(S.t, 0.0f, 400000.0f);
    for (int i = 0; i < N; i++) {
        t += 1.0f;
        if (t >= len) {
            t = 0.0f;
            S.step = (S.step + 1) & 15;
            len = full * (S.step & 1 ? 1.0f - sw : 1.0f + sw);
            if (patt[pt] >> S.step & 1)
                S.side ^= 1;
        }
        float open = (patt[pt] >> S.step & 1) && t < on * len ? 1.0f : 0.0f;
        g0 = MA(e, open * (S.side ? 1.0f - pan : 1.0f) - g0, g0), g1 = MA(e, open * (S.side ? 1.0f : 1.0f - pan) - g1, g1);
        float a = clampf(buf[2 * i], -16.0f, 16.0f), b = clampf(buf[2 * i + 1], -16.0f, 16.0f);
        l0 = MA(0.055f, a - l0, l0), l1 = MA(0.055f, b - l1, l1);
        /* closed: silence, or what a dull filter leaves */
        buf[2 * i] = lv * MA(1.0f - dep * (1.0f - g0), a, dep * (1.0f - g0) * fl * l0);
        buf[2 * i + 1] = lv * MA(1.0f - dep * (1.0f - g1), b, dep * (1.0f - g1) * fl * l1);
        lv += dl, dep += dd, fl += df;
    }
    ST.g[0] = g0, ST.g[1] = g1, ST.lp[0] = l0, ST.lp[1] = l1, ST.lv = lv, ST.par[0] = dep, ST.par[1] = fl;
    S.t = t;
}
