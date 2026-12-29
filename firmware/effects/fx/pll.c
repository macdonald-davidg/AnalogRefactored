/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Phase-locked-loop harmonizer (DST slot). Our own code.
 *
 * - Two amplifiers make the note some fifty times as large, a comparator turns it into a square wave: that is voice one.
 * - A CD4046 runs an oscillator of its own and compares it, divided by Multiply in a CD4017, with the note, edge by edge (its second comparator). The difference charges a capacitor over Response
 *   and Loop Track, whose voltage steers the oscillator: voice two, Multiply times the note, once it has caught it. A second CD4017 divides that again: voice three, one clock wide.
 * - Three volumes, 1M each, a follower that cannot go below ground, 10k with 10n and Shape behind it.
 * Track, ours: Steady (0) puts a pitch finder of our own in the place of the two amplifiers and the comparator, which take every overtone, every second string and every bit of noise for the note.
 * It compares the last 29 ms below 900 Hz with themselves, shifted (normalized square difference, 5.5 kHz), and lets an oscillator of its own run at what it found: that one the loop follows. It opens only
 * when something with a pitch is loud enough, keeps the last pitch while there is none, and wants another pitch confirmed, an octave more often. Circuit (1): as it was built.
 * Oscillator after TI's SCHA002A: the current (V - 1.5) / (R1 + 1k) charges 20n from -0.6 V to half the supply, twice a cycle; the paper's formula (8) gives twenty times that and does not meet the data sheet's 1.2 MHz.
 * Every edge has its own place between the samples; what comes out are steps, each drawn with a cubic spline so that it does not alias, the spline's dullness taken out again. */
#include "../sdk/fx.h"
enum { P_SQ, P_MUL, P_DIV, P_X, P_BY, P_PRE, P_TRIG, P_LAG, P_TRACK, P_RESP, P_SPEED, P_SHAPE, P_LEVEL, P_MODE, NK };
enum { RING = 512, W = 160, LAGS = 140, SHARE = 20 };             /* at 5.5 kHz: 29 ms are compared, down to 39 Hz, over seven blocks */
static struct { float c4, lp, c3, node, vc, ph, last, m, r[4], lev[2], cur, z1, z2, hp, fl, og, os, ov[3], lo[2][2], x[RING], w[W + LAGS + 2], nd[LAGS + 2], en, now, want, pk, rp, rf, gate; } ST;
static struct { int clean, up, pd, cm, cd, vco, div, xn, lag, count, open, hold; } S;
#define VDD 11.85f
#define RAIL 10.5f                                                  /* the TL074 stops 1.35 V before its supplies */
#define TS (1.0f / FS)

INL float audio(float k) { return (dsp_exp2(0.0633985f * clampf(k, 0.0f, 100.0f)) - 1.0f) * 0.0125f; }          /* a pot of taper A */
void ctl(const float *params, const uint32_t *word)
{
    (void)word, (void)params;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    ST.og = -1.0f;
    S.clean = 1, S.up = S.pd = S.cm = S.cd = S.vco = S.div = 0;
    S.xn = S.lag = S.count = S.open = S.hold = 0;
}

/* integral of the cubic spline from -2 to x, for x -2..-1 and -1..0 */
INL float far_(float x) { float a = x + 2.0f; a *= a; return a * a * (1.0f / 24.0f); }
INL float near_(float x) { return MA(MA(MA(-0.125f, x, -1.0f / 3.0f), x * x, 2.0f / 3.0f), x, 0.5f); }
/* a step of height j, a (0..1) samples before the present one */
INL void step(float *restrict r, float j, float a)
{
    r[0] = MA(j, far_(a - 2.0f), r[0]);
    r[1] = MA(j, near_(a - 1.0f), r[1]);
    r[2] = MA(j, -near_(-a), r[2]);
    r[3] = MA(j, -far_(-1.0f - a), r[3]);
}

/* the highest place near i, on a parabola through three points; its height in *h */
INL float top_(const float *d, int i, float *h)
{
    const float a = d[i - 1], b = d[i], c = d[i + 1], q = a - 2.0f * b + c, m = q < -1e-9f ? clampf(0.5f * (a - c) / q, -1.0f, 1.0f) : 0.0f;
    *h = MA(-0.25f * (a - c), m, b);
    return (float)i + m;
}

/* the pitch from the finished comparison, in turns per sample of 44.1 kHz; 0: nothing here has a pitch */
static float pitch(const float *d)
{
    int i = 2, p = 0;
    float best = 0.0f, h;
    while (i < LAGS - 1 && d[i] > 0.0f)
        i++;
    for (int k = i; k < LAGS; k++)
        if (d[k] > best && d[k] >= d[k - 1] && d[k] >= d[k + 1])
            best = d[k];
    if (best < 0.8f)
        return 0.0f;
    for (int k = i; k < LAGS && !p; k++)
        if (d[k] > 0.9f * best && d[k] >= d[k - 1] && d[k] >= d[k + 1])
            p = k;
    if (!p)
        return 0.0f;
    float t = top_(d, p, &h), n = 1.0f;
    while (n < 16.0f) {                                             /* the place at twice, four times ... the period says it more exactly */
        int k = (int)(2.0f * t + 0.5f);
        if (k > LAGS - 2)
            break;
        k += d[k + 1] > d[k] ? 1 : d[k - 1] > d[k] ? -1 : 0;
        if (k > LAGS - 1)
            break;
        const float z = top_(d, k, &h);
        if (h < 0.7f * best)
            break;
        t = z, n *= 2.0f;
    }
    return n / (8.0f * t);
}

/* one block's share of the finder */
static void find(const float *buf, float thr)
{
    bq_t q;
    bq_low(&q, 900.0f, 0.7071f, FS);
    float pk = ST.pk;
    for (int i = 0; i < N; i++) {
        const float a = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f)), x = bq_run(&q, ST.lo[1], bq_run(&q, ST.lo[0], a)), m = x < 0.0f ? -x : x;
        pk = m > pk ? m : pk * 0.9995f;                             /* falls to a third in 45 ms */
        if ((i & 7) == 7)
            ST.x[S.xn] = x, S.xn = (S.xn + 1) & (RING - 1);
    }
    ST.pk = pk;
    if (!S.lag) {
        float e = 1e-9f;
        for (int i = 0; i < W + LAGS + 2; i++)                      /* they lie still, in one piece, while they are compared */
            ST.w[i] = ST.x[(S.xn - W - LAGS - 2 + i) & (RING - 1)];
        for (int i = 0; i < W; i++)
            e = MA(ST.w[i], ST.w[i], e);
        ST.en = 2.0f * e, ST.nd[0] = 1.0f;
    }
    float en = ST.en;
    for (int k = 0; k < SHARE; k++) {
        const int t = ++S.lag;
        const float *restrict a = ST.w, *restrict b = ST.w + t, *const end = a + W;
        float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
        do {
            const float a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3], b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3];
            const float a4 = a[4], a5 = a[5], a6 = a[6], a7 = a[7], b4 = b[4], b5 = b[5], b6 = b[6], b7 = b[7];
            s0 = MA(a0, b0, s0), s1 = MA(a1, b1, s1), s2 = MA(a2, b2, s2), s3 = MA(a3, b3, s3);
            s0 = MA(a4, b4, s0), s1 = MA(a5, b5, s1), s2 = MA(a6, b6, s2), s3 = MA(a7, b7, s3);
            a += 8, b += 8;
        } while (a != end);
        const float o = ST.w[t - 1], z = ST.w[t + W - 1];
        en = MA(z, z, MA(-o, o, en));
        ST.nd[t] = 2.0f * (s0 + s1 + s2 + s3) / (en > 1e-9f ? en : 1e-9f);
    }
    ST.en = en;
    if (S.lag >= LAGS) {
        S.lag = 0, ST.nd[LAGS + 1] = -1.0f;
        const float f = pk > 0.5f * thr ? pitch(ST.nd) : 0.0f;
        if (f > 0.0f) {
            const float r = f / (ST.now > 1e-6f ? ST.now : 1e-6f), w = f / (ST.want > 1e-6f ? ST.want : 1e-6f);
            const int octave = (r > 1.94f && r < 2.06f) || (r > 0.485f && r < 0.515f) || (r > 2.91f && r < 3.09f) || (r > 0.323f && r < 0.343f);
            S.count = w > 0.97f && w < 1.03f ? S.count + 1 : 1;
            ST.want = f;
            if (!S.open || (r > 0.97f && r < 1.03f) || S.count >= (octave ? 5 : 2))
                ST.now = f;
        }
        if (pk > thr && f > 0.0f && S.count >= 2) {
            if (!S.open)
                ST.rf = ST.now;                                     /* a new note starts at its own pitch, the loop swoops there */
            S.open = 1;
        }
    }
    if (pk < 0.5f * thr)
        S.open = 0;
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
    const float g1 = MA(9.09f, audio(params[P_PRE]), 0.909f), th = 0.012f * clampf(params[P_TRIG], 0.0f, 100.0f) - 0.6f;       /* 1k and 10k; the two diodes hold the pot at +-0.6 V */
    const int mul = (int)clampf(params[P_X] + 0.5f, 1.0f, 9.0f), by = (int)clampf(params[P_BY] + 0.5f, 2.0f, 9.0f), sp = (int)clampf(params[P_SPEED] + 0.5f, 0.0f, 2.0f);
    const float cs = sp == 2 ? 33.47e-6f : sp ? 2.67e-6f : 0.47e-6f, rl = 5e5f * audio(100.0f - params[P_TRACK]) + 10.0f, rr = 2e6f * k01(100.0f - params[P_RESP]) + 200.0f;
    const float share = rl / (rl + rr), per = TS / ((rl + rr) * cs), kf = TS / ((1e3f + 1e4f * k01(100.0f - params[P_LAG])) * 20e-9f * 2.0f * (0.5f * VDD + 0.6f));
    const float rw = 2.5e5f * k01(100.0f - params[P_SHAPE]), sk = 1.0f / (1.0f + 2.0f * FS * 10e-9f * (rw + 9.09e3f)), b0 = (1.0f + 2.0f * FS * 10e-9f * rw) * sk, b1 = (1.0f - 2.0f * FS * 10e-9f * rw) * sk, a1 = (1.0f - 2.0f * FS * 10e-9f * (rw + 9.09e3f)) * sk;
    const float vol[3] = { audio(params[P_SQ]) * (1.0f / 3.0f), audio(params[P_MUL]) * (1.0f / 3.0f), audio(params[P_DIV]) * (1.0f / 3.0f) }, tl = 0.5f * audio(params[P_LEVEL]);
    const float sh = 0.234f + 900.0f / (rw + 9.09e3f);              /* takes back the spline's dullness and that of the filter made of steps, up to 12 kHz */
    const int steady = params[P_MODE] < 0.5f;
    if (steady)
        find(buf, db2lin(MA(0.3f, clampf(params[P_TRIG], 0.0f, 100.0f), MA(-0.2f, clampf(params[P_PRE], 0.0f, 100.0f) - 60.0f, -65.0f))));
    else
        S.open = 0, ST.gate = 1.0f;
    const float want = ST.now, on = S.open ? 1.0f : 0.0f, sl = S.open ? 0.005f : 0.00015f;       /* out again: 0.15 s */
    float rp = ST.rp, rf = ST.rf, gate = ST.gate;
    if (ST.og < 0.0f)
        ST.og = g1, ST.os = tl, ST.ov[0] = vol[0], ST.ov[1] = vol[1], ST.ov[2] = vol[2];
    const float dg = (g1 - ST.og) * (1.0f / N), ds = (tl - ST.os) * (1.0f / N), d0 = (vol[0] - ST.ov[0]) * (1.0f / N), d1 = (vol[1] - ST.ov[1]) * (1.0f / N), d2 = (vol[2] - ST.ov[2]) * (1.0f / N);
    float g = ST.og, lvl = ST.os, v0 = ST.ov[0], v1 = ST.ov[1], v2 = ST.ov[2];
    float c4 = ST.c4, lp = ST.lp, c3 = ST.c3, node = ST.node, vc = ST.vc, ph = ST.ph, last = ST.last, m = ST.m, cur = ST.cur, z1 = ST.z1, z2 = ST.z2, hp = ST.hp, fl = ST.fl, r[4] = { ST.r[0], ST.r[1], ST.r[2], ST.r[3] };
    float b2 = ST.lev[0], b = ST.lev[1];                            /* the level at the last two samples */
    int up = S.up, pd = S.pd, cm = S.cm % mul, cd = S.cd % by, vco = S.vco, dv = S.div;

    for (int i = 0; i < N; i++) {
        float u = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f));
        g += dg, lvl += ds, v0 += d0, v1 += d1, v2 += d2;
        float at = 2.0f;                                            /* when the comparator turns, 0..1 into this sample */
        if (steady) {
            rf = MA(0.01f, want - rf, rf), gate = MA(sl, on - gate, gate);
            if (S.open) {
                const float to = up ? 0.5f : 1.0f, old = rp;
                rp += rf;
                if (rp >= to)
                    at = clampf((to - old) / (rf + 1e-9f), 0.0f, 0.9999f), rp = up ? rp : rp - 1.0f;
            }
        } else {
            /* 1k and 10u under the first amplifier, so 0 Hz passes with gain 1; 220n and 200k; -5 with 47p; 100n */
            c4 = MA(0.002265f, u - c4, c4);
            float a = clampf(MA(g * 1.1f, u - c4, u), -RAIL, RAIL);
            c3 = MA(0.000515f, a - c3, c3);
            lp = MA(0.3829f, -5.0f * (a - c3) - lp, lp);
            float o = clampf(lp, -RAIL, RAIL);
            node = MA(0.00206f, o - node, node);
            float was = last, now = 0.909091f * (o - node) - th;
            last = now;
            if (up ? now < 0.0f : now > 0.0f)
                at = clampf(was / (was - now + (up ? 1e-20f : -1e-20f)), 0.0f, 0.9999f);
        }

        /* 10u behind the comparator and 150k into the CMOS input, whose own diodes hold it between -0.6 V and 0.6 V above the supply */
        float s = m + (up ? RAIL : -RAIL);
        m += (s > VDD + 0.6f ? VDD + 0.6f - s : s < -0.6f ? -0.6f - s : 0.0f) * (TS / 1.5f);
        const float hi = clampf(m + RAIL, -RAIL, RAIL), lo = clampf(m - RAIL, -RAIL, RAIL);

        float t = 0.0f, lv = clampf(MA(v0, up ? hi : lo, VDD * MA(v1, (float)vco, v2 * (float)dv)), 0.0f, VDD);
        cur = lv;                                                   /* volumes and the slow middle of the square wave move without steps */
        for (int e = 0; e < 6; e++) {                               /* from one edge to the next */
            float vn = pd > 0 ? MA(share, VDD - vc, vc) : pd < 0 ? MA(-share, vc, vc) : vc, f = (vn - 1.5f) * kf, w = 1.0f - t;
            f = clampf(f, 0.0f, 1.0f);
            float next = f > 1e-9f ? (0.5f - ph) / f : 2.0f, sig = at - t;
            int k = 0;
            if (sig < w && at < 1.5f && sig <= next)
                w = sig < 0.0f ? 0.0f : sig, k = 1;
            else if (next < w)
                w = next < 0.0f ? 0.0f : next, k = 2;
            t += w;
            ph = MA(f, w, ph);
            if (pd)
                vc = MA(per * w, (pd > 0 ? VDD : 0.0f) - vc, vc);
            if (!k)
                break;
            if (k == 1) {
                up = !up, at = 2.0f;
                if (up && pd < 1)
                    pd++;
            } else {
                ph = 0.0f, vco = !vco;
                if (vco) {                                          /* the first counter takes the rising edges, the second, behind an inverter, the falling ones */
                    if (++cm >= mul) {
                        cm = 0;
                        if (pd > -1)
                            pd--;
                    }
                } else {
                    if (++cd >= by)
                        cd = 0;
                    dv = cd != 1;
                }
            }
            lv = clampf(MA(v0, up ? hi : lo, VDD * MA(v1, (float)vco, v2 * (float)dv)), 0.0f, VDD);
            step(r, lv - cur, 1.0f - t);
            cur = lv;
        }
        /* sample i - 2 is finished now */
        float y = b2 + r[0];
        r[0] = r[1], r[1] = r[2], r[2] = r[3], r[3] = 0.0f;
        b2 = b, b = cur;
        float q = MA(1.0f + 2.0f * sh, z1, -sh * (y + z2));
        z2 = z1, z1 = y;
        float x = MA(b0, q, fl);
        fl = MA(b1, q, -a1 * x);
        hp = MA(0.0001f, x - hp, hp);                               /* 2.2u behind it */
        buf[2 * i] = buf[2 * i + 1] = lvl * gate * (x - hp);
    }
    ST.c4 = c4, ST.lp = lp, ST.c3 = c3, ST.node = node, ST.vc = vc, ST.ph = ph, ST.last = last, ST.m = m, ST.cur = cur, ST.z1 = z1, ST.z2 = z2, ST.hp = hp, ST.fl = fl;
    ST.rp = rp, ST.rf = rf, ST.gate = gate;
    ST.lev[0] = b2, ST.lev[1] = b;
    for (int i = 0; i < 4; i++)
        ST.r[i] = r[i];
    ST.og = g1, ST.os = tl, ST.ov[0] = vol[0], ST.ov[1] = vol[1], ST.ov[2] = vol[2];
    S.up = up, S.pd = pd, S.cm = cm, S.cd = cd, S.vco = vco, S.div = dv;
}
