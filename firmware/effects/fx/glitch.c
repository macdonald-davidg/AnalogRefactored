/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Glitch (MOD slot): in time with the music it repeats, reverses or slows short pieces of what was just played. Two reading heads with a crossfade, so jumps do not click.
 * Our own design. */
#include "../sdk/fx.h"
enum { P_MODE, P_RATE, P_CHANCE, P_SLICE, P_PITCH, P_MIX, P_FADE, P_HOLD, P_LEVEL, P_SYNC, NK };
#define DL 32768u
static SLOW float dl[2][DL];
static struct { float pos[2], spd[2], x, mix, lv, len, run; } ST;     /* pos: samples behind the writing head; head 0 now, head 1 fading out */
static struct { uint32_t w, seed, from; float t, step; int act, live[2], rep, clean, hold, have; } S;       /* have: samples written since the start; older ones are never read */

static void start(const float *p)
{
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    ST.mix = k01(p[P_MIX]), ST.lv = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f), ST.x = 1.0f;
    S.w = 0, S.seed = 12345, S.t = 0.0f, S.step = 11025.0f, S.act = 0, S.live[0] = S.live[1] = 1, S.rep = 0, S.hold = 0, S.have = 0, S.clean = 1;
}
static void jump(int live, float pos, float spd)
{
    ST.pos[1] = ST.pos[0], ST.spd[1] = ST.spd[0], S.live[1] = S.live[0];
    ST.pos[0] = pos, ST.spd[0] = spd, S.live[0] = live, ST.x = 0.0f;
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e6f) || !(S.t >= 0.0f && S.t < 1e6f))
        start(params);
    S.clean = 0;
    static const float div_[6] = { 2.0f, 3.0f, 4.0f, 6.0f, 8.0f, 16.0f };
    float ms = params[P_SYNC] >= 0.5f ? note_ms(params[P_RATE], *beat) : 1000.0f / clampf(params[P_RATE], 1.5f, 20.0f);
    while (ms > 360.0f)                                             /* the memory holds two steps */
        ms *= 0.5f;
    float full = clampf(ms, 50.0f, 360.0f) * (FS * 0.001f), dv = div_[(int)(clampf(params[P_SLICE], 0.0f, 5.0f) + 0.5f)], fade = 1.0f / (FS * 0.001f * (1.0f + 0.14f * clampf(params[P_FADE], 0.0f, 100.0f)));
    float bend = dsp_exp2(clampf(params[P_PITCH], -12.0f, 12.0f) * (1.0f / 12.0f)), chance = k01(params[P_CHANCE]), mix = ST.mix, dm = (k01(params[P_MIX]) - mix) * (0.2f / N), lv = ST.lv, dl_ = (0.02f * clampf(params[P_LEVEL], 0.0f, 100.0f) - lv) * (0.2f / N);
    int mode = (int)(clampf(params[P_MODE], 0.0f, 4.0f) + 0.5f), hold = params[P_HOLD] >= 0.5f;
    if (fade * full / dv < 2.0f)
        fade = 2.0f * dv / full;
    if (hold && !S.hold && (float)S.have < full / dv + 8.0f)
        hold = 0;
    if (hold && !S.hold)                                            /* the footswitch: repeat what was just played until it is let go */
        S.act = 9, S.rep = 0, ST.len = full / dv, ST.run = 0.0f, S.from = S.w - (uint32_t)ST.len, jump(0, ST.len, 1.0f);
    if (!hold && S.hold)
        S.act = 0, S.t = 0.0f, S.step = full, jump(1, 0.0f, 0.0f);
    S.hold = hold;
    for (int i = 0; i < N; i++) {
        uint32_t w = S.w;
        float a = clampf(buf[2 * i], -16.0f, 16.0f), b = clampf(buf[2 * i + 1], -16.0f, 16.0f), o[2], p[2];
        if (S.act != 9)                                             /* a held piece stays in the memory */
            dl[0][w & (DL - 1)] = a, dl[1][w & (DL - 1)] = b, S.w++, S.have += S.have < (int)DL;
        S.t += 1.0f;
        if (S.act != 9 && S.t >= S.step) {                          /* a new step: what happens in it? */
            S.t = 0.0f, S.step = full;
            int go = 0.5f + 0.5f * noise(&S.seed) < chance && (float)S.have > full + 8.0f, m = mode;
            if (m == 4) {
                float r = 0.5f + 0.5f * noise(&S.seed);
                m = r < 0.45f ? 0 : r < 0.65f ? 1 : r < 0.85f ? 2 : 3;
            }
            int was = S.act;
            S.act = go ? m + 1 : 0, S.rep = 0;
            if (S.act == 2)
                jump(0, 2.0f, -1.0f);                               /* backwards through the step that just ended */
            else if (S.act == 3)
                jump(0, 2.0f, 0.5f);                                /* half speed */
            else if (S.act == 4)
                jump(0, 2.0f, 1.0f);                                /* a tape that stops */
            else if (was)
                jump(1, 0.0f, 0.0f);
            if (S.act == 1)                                         /* the first piece passes, then it comes again and again */
                ST.len = full / dv, ST.run = 0.0f, S.from = w;
        }
        if (S.act == 1 || S.act == 9) {
            ST.run += 1.0f;
            if (ST.run >= ST.len) {                                 /* the same piece again, each time bent a little further */
                float sp = 1.0f;
                S.rep = S.rep < 24 ? S.rep + 1 : 24;
                for (int k = 0; k < S.rep; k++)
                    sp = clampf(sp * bend, 0.25f, 4.0f);
                ST.run = 0.0f, ST.len = sp > 1.0f ? full / dv / sp : full / dv;
                jump(0, clampf((float)(w - S.from), 2.0f, (float)DL - 8.0f), sp);
            }
        }
        if (S.act == 4)
            ST.spd[0] = clampf(ST.spd[0] - 1.0f / S.step, 0.0f, 1.0f);
        ST.x = clampf(ST.x + fade, 0.0f, 1.0f);
        float g = ST.x * ST.x * (3.0f - 2.0f * ST.x);
        o[0] = o[1] = 0.0f;
        for (int h = 0; h < 2; h++) {
            float gg = h ? 1.0f - g : g;
            if (gg <= 0.0f)
                continue;
            if (S.live[h])
                p[0] = a, p[1] = b;
            else {
                float d = clampf(ST.pos[h], S.act == 9 ? 3.0f : 2.0f, (float)DL - 4.0f);
                p[0] = tap(dl[0], DL - 1, w + 1, d), p[1] = tap(dl[1], DL - 1, w + 1, d);
                ST.pos[h] = ST.pos[h] + (S.act == 9 ? 0.0f : 1.0f) - ST.spd[h];
            }
            o[0] = MA(gg, p[0], o[0]), o[1] = MA(gg, p[1], o[1]);
        }
        buf[2 * i] = lv * MA(mix, o[0] - a, a), buf[2 * i + 1] = lv * MA(mix, o[1] - b, b);
        mix += dm, lv += dl_;
    }
    ST.mix = mix, ST.lv = lv;
}
