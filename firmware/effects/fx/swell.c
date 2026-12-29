/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Slow attack (PRE slot): fades every note in like a violin bow. A quick and a slow measure of the level find the attacks; each one closes the gate within a few
 * milliseconds and opens it again along a curve. Works on the clean guitar at the front of the chain. Our own design.
 * a JFET across the sound (22k) whose gate runs down to the edge of its curve through the Attack pot and .68 uF, so the sound comes up evenly in
 * decibels from -40 dB, in the original within 50 ms at most; it stays up while the note is above Sens and shuts when it falls below: only a gap starts the next swell.
 * Sync: Attack is a note value of the tempo, so a swell is full on the beat. */
#include "../sdk/fx.h"
enum { P_ATT, P_SENS, P_CURVE, P_FLOOR, P_HOLD, P_REL, P_LEVEL, P_MODEL, P_SYNC, NK };
static struct { float fast, slow, x, g, lv, look[N], hp; } ST;
static struct { int state, wait, clean; } S;

static void start(const float *p) { zero((float *)(void *)&ST, sizeof(ST) / 4); ST.lv = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f); S.state = 0, S.wait = 0, S.clean = 1; }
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
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f)) {
        start(params);
        S.clean = 0;
    }
    float sens = clampf(params[P_SENS], 0.0f, 100.0f), th = db2lin(-20.0f - 0.45f * sens), jump = 2.6f - 0.014f * sens;
    float up = (float)N / (clampf(params[P_SYNC] >= 0.5f ? note_ms(params[P_ATT], *beat) : params[P_ATT], 10.0f, 4000.0f) * 0.001f * FS), fl = clampf(params[P_FLOOR], -80.0f, 0.0f), rel = (float)N / (clampf(params[P_REL], 20.0f, 4000.0f) * 0.001f * FS), cur = dsp_exp2(2.0f * k01(params[P_CURVE]));
    fl = fl < -79.5f ? 0.0f : db2lin(fl);
    float pk = 0.0f;
    for (int i = 0; i < N; i++) {
        float a = buf[2 * i];
        a = a < 0.0f ? -a : a;
        pk = a > pk ? a : pk;
    }
    pk = clampf(pk, 0.0f, 8.0f);
    ST.fast = pk > ST.fast ? pk : MA(0.09f, pk - ST.fast, ST.fast);
    int slow = params[P_MODEL] >= 0.5f;
    int hit = slow ? ST.fast > th && S.state == 0 : ST.fast > th && ST.fast > jump * ST.slow && S.wait == 0;
    ST.slow = MA(ST.fast > ST.slow ? 0.10f : 0.05f, ST.fast - ST.slow, ST.slow);
    if (S.wait > 0)
        S.wait--;
    if (hit)
        S.state = 1, S.wait = (int)(clampf(params[P_HOLD], 20.0f, 1000.0f) * 0.001f * FS / N), ST.slow = ST.fast;
    if (slow && ST.fast < 0.5f * th)
        S.state = 0;
    if (S.state == 1) {                                             /* close within one block */
        ST.x = 0.0f, S.state = 2;
    } else if (S.state == 2) {
        ST.x += up;
        ST.x = ST.x > 1.0f ? 1.0f : ST.x;
        if (ST.fast < 0.5f * th)
            S.state = 0;
    } else
        ST.x = ST.x > rel ? ST.x - rel : 0.0f;
    float g0 = ST.g, g1 = slow ? dsp_exp2(6.6439f * (ST.x - 1.0f)) : MA(1.0f - fl, ST.x > 0.0f ? dsp_exp2(cur * flog2(ST.x)) : 0.0f, fl), dg = (g1 - g0) * (1.0f / N), l = ST.lv, dl = (0.02f * clampf(params[P_LEVEL], 0.0f, 100.0f) - l) * (0.2f / N);
    ST.g = g1;
    for (int i = 0; i < N; i++) {                                   /* the signal comes one block (1.5 ms) late: the gate is shut before the pick is heard */
        float x = clampf(buf[2 * i], -16.0f, 16.0f), y = ST.look[i];
        ST.look[i] = x;
        buf[2 * i] = buf[2 * i + 1] = y * g0 * l;
        g0 += dg, l += dl;
    }
    ST.lv = l;
}
