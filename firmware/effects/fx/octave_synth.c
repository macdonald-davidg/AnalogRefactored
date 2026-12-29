/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Guitar synthesizer without a synthesizer (MOD slot): four voices made from the note itself, a filter that travels, a new envelope. Our own design and code, 2026-12-28; the box of 1978 gave the idea of the
 * four voices and the travelling filter, none of its circuit is in here.
 *
 * - Preamp of up to 27 dB. The detectors hear the note below 900 Hz (bass: 400 Hz), two poles twice.
 * - Voices: the guitar; Octave, the rectified note without its mean; Square, the note's sign rounded over an eighth of its height, as strong as the note was at its start; Sub, the note turned over at every second
 *   turn, which is half its pitch. A turn is counted when the note passes 60 % of its own height upwards after having been 60 % below.
 * - New note: the loudness in octaves runs away from its own mean of the last 25 ms; end: it falls as fast, or it is below -60 dB.
 * - Filter: two poles with resonance and a third one behind, all at one frequency from 70 Hz over seven octaves (bass: 40 Hz). It jumps to Start (4 ms) and goes to Stop at so many octaves a second (Sweep: 1.5 to 200).
 * - The note comes in over Attack (2 ms to 1.5 s) and goes within 15 ms. */
#include "../sdk/fx.h"
enum { P_PRE, P_GTR, P_OCT, P_SQ, P_SUB, P_ATT, P_RESO, P_START, P_STOP, P_RATE, P_TRIG, P_VER, P_LEVEL, NK };
static struct { float lo[2][2], pp, pn, el, mean, held, o1, o2, turn, oct, amp, s1, s2, s3, dc, g[5], lv; } ST;
static struct { int clean, high, d, on, wait; } S;

void ctl(const float *params, const uint32_t *word)
{
    (void)word, (void)params;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    ST.lv = -1.0f, ST.el = ST.mean = -20.0f, ST.turn = 1.0f, ST.oct = 3.0f;
    S.clean = 1, S.high = S.d = S.on = S.wait = 0;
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, 0);
    S.clean = 0;
    const int bass = params[P_VER] >= 0.5f;
    const float k = k01(params[P_TRIG]), base = bass ? 5.32f : 6.13f;
    const float a0 = k01(params[P_START]), a1 = k01(params[P_STOP]), start = MA(7.0f, a0, base), stop = MA(7.0f, a1, base);
    const float to[5] = { db2lin(0.27f * clampf(params[P_PRE], 0.0f, 100.0f)), k01(params[P_GTR]), 2.6f * k01(params[P_OCT]), 0.9f * k01(params[P_SQ]), 1.5f * k01(params[P_SUB]) };
    const float lv1 = 0.0025f * clampf(params[P_LEVEL], 0.0f, 100.0f), rate = 1.5f * dsp_exp2(0.0706f * clampf(params[P_RATE], 0.0f, 100.0f)) * (4.0f / FS);
    const float in = sec_pole(0.002f * dsp_exp2(0.0955f * clampf(params[P_ATT], 0.0f, 100.0f)), 1.0f / FS), out = sec_pole(0.004f, 1.0f / FS), damp = 1.6f * dsp_exp2(-0.036f * clampf(params[P_RESO], 0.0f, 100.0f));
    const float need = 1.6f - 1.3f * k, rel = bass ? 0.0005f : 0.0009f;       /* the peaks' holders: 45 and 25 ms */
    float g[5], dg[5];
    for (int i = 0; i < 5; i++)
        g[i] = ST.lv < 0.0f ? to[i] : ST.g[i], dg[i] = (to[i] - g[i]) * (1.0f / N), ST.g[i] = to[i];
    float lv = ST.lv < 0.0f ? lv1 : ST.lv, dl = (lv1 - lv) * (1.0f / N);
    ST.lv = lv1;
    bq_t q;
    bq_low(&q, bass ? 400.0f : 900.0f, 0.7071f, FS);
    float pp = ST.pp, pn = ST.pn, el = ST.el, mean = ST.mean, held = ST.held, o1 = ST.o1, o2 = ST.o2, turn = ST.turn, oct = ST.oct, amp = ST.amp, s1 = ST.s1, s2 = ST.s2, s3 = ST.s3, dc = ST.dc;
    int high = S.high, d = S.d, on = S.on, wait = S.wait;
    for (int b = 0; b < N; b += 4) {
        /* what the note does, every four samples */
        const float size = pp - pn;
        el = flog2(size * 0.5f + 1e-6f);
        const float rise = el - mean;
        mean = MA(rise > 0.0f ? 0.0036f : 0.0072f, rise, mean);
        wait -= wait > 0;
        if (el > -10.0f && rise > need && (!on || !wait)) {         /* a new note; the next one 60 ms later at the earliest */
            on = 1, wait = 660;
            oct = MA(0.5f, start - oct, oct), held = 0.0f;
            mean = el;
        } else if (on && (el < -10.0f || rise < -2.4f + k))
            on = 0;
        if (wait > 616)                                             /* the first 4 ms: jump to Start */
            oct = MA(0.09f, start - oct, oct);
        else {
            const float w = stop - oct;
            oct += clampf(w, -rate, rate);
        }
        held = size * 0.5f > held ? size * 0.5f : on ? held : MA(-0.01f, held, held);
        float s, c;
        dsp_sincos(DSP_PI * clampf(dsp_exp2(oct), 30.0f, 13000.0f) / FS, &s, &c);
        const float t = s / c, h = 1.0f / MA(t, t + damp, 1.0f), h3 = t / (1.0f + t);
        for (int i = b; i < b + 4; i++) {
            const float a = clampf(0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f)) * g[0], -8.0f, 8.0f);
            const float x = bq_run(&q, ST.lo[1], bq_run(&q, ST.lo[0], a));
            pp = MA(x > pp ? 0.05f : rel, x - pp, pp), pn = MA(x < pn ? 0.05f : rel, x - pn, pn);
            const float mid = 0.5f * (pp + pn), y = x - mid, lim = 0.3f * (pp - pn);
            if (!high && y > lim)
                high = 1, d = !d;
            else if (high && y < -lim)
                high = 0;
            turn = MA(0.03f, (d ? 1.0f : -1.0f) - turn, turn);
            const float r = x < 0.0f ? -x : x;                      /* an octave up: less its mean, 90 Hz twice */
            o1 = MA(0.0127f, r - o1, o1);
            o2 = MA(0.0127f, r - o1 - o2, o2);
            const float sq = held * ftanh(9.6f * y / (pp - pn + 1e-3f));
            float v = MA(g[1], a, MA(g[2], r - o1 - o2, MA(g[3], sq, g[4] * x * turn)));
            for (int j = 0; j < 5; j++)
                g[j] += dg[j];
            v = 2.0f * ftanh(0.5f * v);
            const float hi = (v - MA(t + damp, s1, s2)) * h, bp = MA(t, hi, s1), lp = MA(t, bp, s2);
            s1 = 2.0f * bp - s1, s2 = 2.0f * lp - s2;
            const float u = h3 * (lp - s3), l3 = u + s3;
            s3 = l3 + u;
            amp = MA(on ? in : out, (on ? 1.0f : 0.0f) - amp, amp);
            dc = MA(0.0021f, l3 - dc, dc);
            buf[2 * i] = buf[2 * i + 1] = lv * amp * 2.0f * ftanh(l3 - dc);
            lv += dl;
        }
        s1 = clampf(s1, -30.0f, 30.0f), s2 = clampf(s2, -30.0f, 30.0f);
    }
    ST.pp = pp, ST.pn = pn, ST.el = el, ST.mean = mean, ST.held = held, ST.o1 = o1, ST.o2 = o2, ST.turn = turn, ST.oct = oct, ST.amp = amp, ST.s1 = s1, ST.s2 = s2, ST.s3 = s3, ST.dc = dc;
    S.high = high, S.d = d, S.on = on, S.wait = wait;
}
