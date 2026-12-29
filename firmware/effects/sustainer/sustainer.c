/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Sustainer. Our own code.
 *
 * Circuit and part values: sus_parts.h is generated from it.
 *
 * Knobs (DSP index order): Sustain, Tone, Volume 0..100; then the mods. A mod knob
 * at 0 ("Off") leaves the part as the version has it, any other position is the part's value:
 *   Diodes 1, Diodes 2   clipping pair of each stage: 1 silicon, 2 germanium, 3 red LED, 4 Schottky, 5 none
 *   Clip nF   C6, C9     capacitor in series with the diodes: larger clips more of the lows
 *   Couple nF C1,C3,C4,C7,C13   coupling capacitors: bass
 *   HiCut pF  C2, C5, C8 collector to base: larger is smoother
 *   Emit ohm  R12, R16   emitter resistors: C10 nF, C11 nF its capacitors: the mid scoop
 *   Gate k    trimmer across R14 (base of the second clipper): starves its bias, gates the decay
 *   Supply V  4..18 (1..3 act as 4: the circuit is dead there), 0 = 9 V
 *
 * Model: each transistor stage is one nonlinear nodal solve per oversampled step (transistor exponential with its
 * emitter resistor, collector-base saturation, the diode pair in series with its capacitor), trapezoidal rule. The
 * unknowns are w = vbe and d = diode voltage; every other quantity is explicit in them. Each stage runs over the whole
 * block before the next (few enough live values for the registers). A stage's load is the next one's input network
 * with its own copy of the capacitor states, ending in that stage's base: its small-signal input resistance up to the
 * base swing at which its diodes hold the collector, a fixed voltage beyond. The tone network, which is linear, loads
 * the third stage exactly. The booster runs at half the clippers' rate.
 * Input: full scale = SUS_VFS volts. Mono in (left), both channels out, as the stock DST modules do.
 *
 * Module contract as geq.c: proc compares the live knobs every block. A part change moves the capacitor charges by the
 * change of the DC operating point, so the audio carries on. Units: V, mA, kOhm, uF, ms. */
#include <stddef.h>
#include "../sdk/dsp.h"
#include "../sdk/eq.h"
#include "sustainer_parts.h"

#ifndef SUS_OS_LOG2
#define SUS_OS_LOG2 2
#endif
#define OS (1 << SUS_OS_LOG2)
#define OSB (SUS_OS_LOG2 > 1 ? OS / 2 : OS)       /* the booster's rate */
#define NP 15
#define SUS_VFS 1.0f
#define VT 0.02585f
#define IVT (1.0f / VT)
#define IBF (1.0f / 400.0f)
#define IS_LOG2 (-37.3024f)           /* log2 of the transistor's Is in mA (5.9e-12) */
#define L2E 1.44269504088896f
#define MAXIT 5
#define NMAX 64
#define MA(a, b, c) __builtin_fmaf((a), (b), (c))     /* a b + c, one VFMA */
#ifndef BIG_W
#define BIG_W 0.003f      /* V: a larger Newton step is followed by another one */
#define BIG_D 0.010f
#endif

enum { P_SUS, P_TONE, P_VOL, P_VER, P_D1, P_D2, P_CLIP, P_COUPLE, P_CF, P_RE, P_R18, P_C10, P_C11, P_GATE, P_VCC };

typedef struct {
    float gi, igci;                  /* series input branch: conductance, 1/(cap conductance) */
    float gf, gcf, gb, gc, re, bcc;  /* Rf, Cf, Rb, Rc, Re; Vcc * gc */
    float gd, igd;                   /* capacitor in series with the diodes */
    float dk, dl;                    /* diodes: 1/(n Vt) and log2 of 2 Is ... see diode() */
    float gl;                        /* load on the collector */
    int nd;                          /* 0 = no diodes */
    float itot, kx, gib, gff, gcf2, gd2, dg;   /* derived in derive() */
    float rin, vm;                   /* small-signal base resistance, base swing where the diodes take over */
    float gls, itots, kxs;           /* gl, itot, kx while the next stage is in that small-signal range */
    float w, d;                      /* solution, kept as the next start */
    float sf, sd;                    /* capacitor states: i = g v - s */
    float vb0, vc0;                  /* DC operating point */
} stage;

static struct {
    float p[NP];
    stage q[3];
    float s1, s3, s4, s7;            /* C1, C3, C4, C7 */
    float i4c, i7c;                  /* their last currents */
    float s4l, s7l;                  /* C4, C7 as seen by the stage before them */
    float g1, g3, g4, g7;            /* their conductances */
    float gtop, gbot;                /* Sustain pot: C3 .. wiper with the capacitor, wiper to ground */
    float m[3][3];                   /* tone network inverse */
    float gt10, gt11, gt12, g19, sh, sl, st;
    float rb4, vb4, re4, rc4, vcc, vb40;
    float hp_a, hp_z, hp_x, hp_y;    /* C13 with the Volume pot */
    float vol;
    float bypass;
    float r8, r13;
    float rs, gi2, k4, k4s, gi2l, gi2s, g4l, i4l, gw, i3, i4, i12, g12, vc40, w4, sat_k, sat_c, idc3, qx, sat_q;   /* derived in derive() */
    float up[SUS_OS_LOG2][2 * HB_N + 2], dn[SUS_OS_LOG2][2 * HB_N + 2];
    float x[NMAX * OS];
    uint32_t its;                    /* Newton iterations of the last block (measurement only) */
} S;

__attribute__((used)) const uint16_t sus_layout[4] = { sizeof(S), offsetof(__typeof__(S), its),
    offsetof(__typeof__(S), q), OS };

static inline float clampf(float x, float lo, float hi)
{
    if (!(x >= lo))
        return lo;
    return x > hi ? hi : x;
}

/* 2^x for |x| < 126 (not checked), cubic, relative error 7.7e-05: it bends the device law that little, no more. */
static inline __attribute__((always_inline)) float fexp2(float x)
{
    int32_t i = (int32_t)(x + 128.0f);
    float f = x - (float)(i - 128);
    float p = MA(MA(MA(0.077907164f, f, 0.226233194f), f, 0.695777096f), f, 0.999927827f);
    return dsp_float(dsp_bits(p) + ((uint32_t)(i - 128) << 23));
}

typedef struct {                     /* a stage's constants and states, held in registers during its loop */
    float itot, kx, gib, gff, re, igd, dk, dl, dg, gi, gl, gcf2, gd2, bcc;
    float w, d, vb, x, sf, sd;
} live;

/* One step of a stage. gie: gi times the open-circuit input voltage, gel: gl times the load's. Newton from the last
 * solution; the last step is applied linearly, another one is taken only after a large one. */
static inline __attribute__((always_inline)) void solve(live *restrict q, float gie, float gel, const int diodes)
{
    float w = q->w, d = q->d, vb, x;
    const float c0 = (gie + q->bcc + gel) * q->itot;    /* sum of the two node equations, solved for vc */
    const float b0 = gie - q->sf;
    int n = 0;
    for (;;) {
        float ie = fexp2(MA(w, IVT * L2E, IS_LOG2 + 0.00360224f));      /* Is (1 + 1/bf) */
        float die = ie * IVT;
        float dvb = MA(q->re, die, 1.0f);
        vb = MA(q->re, ie, w);
        x = MA(-q->kx, vb, MA(-ie, q->itot, c0));
        float mdx = MA(q->kx, dvb, die * q->itot);                      /* -dx/dw */
        /* base node: input + feedback + diodes - saturation - bias - base current; mfw = -df/dw > 0 */
        float f = MA(-q->gib, vb, MA(q->gff, x, MA(-ie, IBF / (1.0f + IBF), b0)));
        float mfw = MA(q->gff, mdx, MA(q->gib, dvb, die * (IBF / (1.0f + IBF))));
        if (__builtin_expect(x < -0.40f, 0)) {
            float ir = fexp2(MA(clampf(x, -1.2f, 0.0f), -IVT * L2E, IS_LOG2 - 2.0f));   /* Is / br */
            f -= ir;
            mfw = MA(ir * IVT, mdx, mfw);
        }
        float dw, dd = 0.0f;
        if (diodes) {
            float a = d * q->dk;
            float ep = fexp2(q->dl + a), en = fexp2(q->dl - a);
            float id = ep - en;
            float gdd = (ep + en) * q->dg;
            f += id;
            float h = MA(-(id + q->sd), q->igd, x - d);          /* series capacitor: x - d = (id + sd) / gd */
            float mhd = MA(gdd, q->igd, 1.0f);
            float det = 1.0f / MA(mfw, mhd, gdd * mdx);
            dw = MA(f, mhd, h * gdd) * det;
            dd = clampf(MA(h, mfw, -(f * mdx)) * det, -0.15f, 0.15f);
            d += dd;
        } else {
            dw = f / mfw;
        }
        dw = clampf(dw, -0.12f, 0.05f);
        w += dw;
        n++;
        if (__builtin_expect((dw < BIG_W && dw > -BIG_W && dd < BIG_D && dd > -BIG_D) || n == MAXIT, 1)) {
            vb = MA(dvb, dw, vb);
            x = MA(-mdx, dw, x);
            break;
        }
    }
    q->w = w;
    q->d = d;
    q->vb = vb;
    q->x = x;
    q->sf = MA(q->gcf2, x, -q->sf);
    if (diodes)
        q->sd = MA(q->gd2, x - d, -q->sd);
#ifdef SUS_COUNT
    S.its += (uint32_t)n;
#endif
}

static inline __attribute__((always_inline)) live load_stage(const stage *q)
{
    return (live){ q->itot, q->kx, q->gib, q->gff, q->re, q->igd, q->dk, q->dl, q->dg, q->gi, q->gl, q->gcf2, q->gd2,
                   q->bcc, q->w, q->d, 0.0f, 0.0f, q->sf, q->sd };
}

static inline __attribute__((always_inline)) void store_stage(stage *q, const live *l)
{
    q->w = l->w;
    q->d = l->d;
    q->sf = l->sf;
    q->sd = l->sd;
}

/* DC operating point (all capacitors open; gdc: DC path from the collector to ground): bisection on w, monotone. */
static void solve_dc(stage *q, float gdc)
{
    float lo = 0.0f, hi = 0.9f, vb = 0.0f, vc = 0.0f, w = 0.0f;
    float itot = 1.0f / (q->gc + gdc);
    for (int i = 0; i < 30; i++) {
        w = 0.5f * (lo + hi);
        float ic = fexp2(w * (IVT * L2E) + IS_LOG2);
        float ie = ic * (1.0f + IBF);
        vb = w + q->re * ie;
        vc = (q->bcc - q->gb * vb - ie) * itot;
        float x = vc - vb;
        float f = q->gf * x - q->gb * vb - ic * IBF;
        if (x < -0.4f)
            f -= fexp2(clampf(x * (-IVT * L2E) + IS_LOG2, -100.0f, 40.0f));
        if (f > 0.0f)
            lo = w;
        else
            hi = w;
    }
    q->vb0 = vb;
    q->vc0 = vc;
    q->w = w;
}

static int popt(float v, float *out)       /* a mod knob: 1 and its value, or 0 when Off */
{
    if (!(v > 0.0f))
        return 0;
    *out = v;
    return 1;
}

static float taper(float k)                /* audio taper, 10 % at half travel */
{
    return (dsp_exp2(clampf(k, 0.0f, 100.0f) * 0.0633985000288463f) - 1.0f) * (1.0f / 80.0f);
}

static void move_state(float *s, float g0, float g1, float dv)   /* same charge plus the DC change dv */
{
    *s = g1 * ((g0 > 0.0f ? *s / g0 : 0.0f) + dv);
}

static void set_volume(const float *p)
{
    float v = taper(p[P_VOL]);
    S.vol = v * SUS_OUT;
}

static void set_sustain(const float *p)
{
    float a = taper(p[P_SUS]);
    float r7 = sus_parts[(int)(clampf(p[P_VER], 0.0f, 15.0f) + 0.5f) & 7][M_R7];
    S.gtop = 1.0f / (100.0f * (1.0f - a) + 1.0f / S.g3);
    S.gbot = 1.0f / (100.0f * a + r7);
    S.rs = 1.0f / (S.gtop + S.gbot);
    S.gi2 = 1.0f / (S.rs + S.q[1].igci);
    S.i3 = 1.0f / S.g3;
    S.i4 = 1.0f / S.g4;
    S.q[1].gi = S.gi2;
    /* C4 and R8 as the booster sees them, ending in stage 2's base: held (l) or its input resistance (s) */
    float z4 = S.r8 + S.i4l, zt = 1.0f / S.gtop;
    float gl = 1.0f / z4, gs = 1.0f / (z4 + S.q[1].rin);
    S.k4 = gl / (S.gbot + gl);
    S.k4s = gs / (S.gbot + gs);
    S.gi2l = 1.0f / (S.rs + z4);
    S.gi2s = 1.0f / (S.rs + z4 + S.q[1].rin);
    S.q[0].gl = 1.0f / (zt + 1.0f / (S.gbot + gl));
    S.q[0].gls = 1.0f / (zt + 1.0f / (S.gbot + gs));
    S.q[1].gl = S.q[2].gi;
    S.q[1].gls = 1.0f / (S.r13 + S.q[2].igci + S.q[2].rin);
    S.q[2].gls = S.q[2].gl;
    for (int k = 0; k < 3; k++) {
        stage *q = &S.q[k];
        q->itot = 1.0f / (q->gc + q->gl);
        q->itots = 1.0f / (q->gc + q->gls);
        q->gib = q->gi + q->gb;
        q->kx = 1.0f + q->gib * q->itot;
        q->kxs = 1.0f + q->gib * q->itots;
        q->gff = q->gf + q->gcf;
        q->gcf2 = 2.0f * q->gcf;
        q->gd2 = 2.0f * q->gd;
        q->dg = q->dk * 0.693147180559945f;
    }
}

/* Q4's collector voltage from its base voltage: w + Re ie(w) = vb by Newton from the last solution (one or two steps),
 * and saturation: there the base draws the current the collector cannot supply, through the tone network's output
 * resistance (sat_k, sat_c), and the collector sits 50 mV above the emitter. That current also charges C12, which
 * shifts the bias on loud notes: qx collects it over a block, sat_q turns it into C12's state. */
static inline float q4(float vb4, int steps)
{
    float w = S.w4, ie = 0.0f;
    while (steps-- > 0) {
        ie = fexp2(w * (IVT * L2E) + (IS_LOG2 + 0.00360224f));
        float die = ie * IVT;
        float dw = clampf((vb4 - w - S.re4 * ie) / (1.0f + S.re4 * die), -0.1f, 0.05f);
        w += dw;
        ie += die * dw;
    }
    S.w4 = w;
    if (ie < 0.0f)
        ie = 0.0f;
    float vc = S.vcc - ie * S.rc4;
    if (vc < ie * S.re4 + 0.05f) {
        vc = (vb4 - w) * S.sat_k + S.sat_c;
        S.qx += vb4 - w - (vc - 0.05f);              /* the base's voltage drop: the current it drew */
    }
    return vc;
}

static void design(const float *p, int full)
{
    const float g2 = 2.0f * FS_KHZ * (float)OS;                     /* 2 / T, per ms */
    int ver = (int)(clampf(p[P_VER], 0.0f, 15.0f) + 0.5f);
    const float *m = sus_parts[ver & 7];
    float r[M_N];
    for (int i = 0; i < M_N; i++)
        r[i] = m[i];
    float v;
    if (popt(p[P_CLIP], &v)) r[M_C6] = r[M_C9] = clampf(v, 5.0f, 2000.0f) * 1e-3f;
    if (popt(p[P_COUPLE], &v)) r[M_C1] = r[M_C3] = r[M_C4] = r[M_C7] = r[M_C13] = clampf(v, 5.0f, 2000.0f) * 1e-3f;
    if (popt(p[P_CF], &v)) r[M_C2] = r[M_C5] = r[M_C8] = clampf(v, 10.0f, 5000.0f) * 1e-6f;
    if (popt(p[P_RE], &v)) r[M_R12] = r[M_R16] = clampf(v, 10.0f, 1000.0f) * 1e-3f;
    if (popt(p[P_R18], &v)) r[M_R18] = clampf(v, 1.0f, 500.0f);
    if (popt(p[P_C10], &v)) r[M_C10] = clampf(v, 0.5f, 500.0f) * 1e-3f;
    if (popt(p[P_C11], &v)) r[M_C11] = clampf(v, 0.5f, 500.0f) * 1e-3f;
    if (popt(p[P_GATE], &v)) {
        v = clampf(v, 5.0f, 1000.0f);
        r[M_R14] = r[M_R14] * v / (r[M_R14] + v);
    }
    float vcc = popt(p[P_VCC], &v) ? clampf(v, 4.0f, 18.0f) : 9.0f;
    static const uint8_t rb[3] = { M_R2, M_R9, M_R14 }, rf[3] = { M_R3, M_R10, M_R15 }, re[3] = { M_R4, M_R12, M_R16 },
                         rc[3] = { M_R5, M_R11, M_R17 }, cf[3] = { M_C2, M_C5, M_C8 };
    float ob[3], oc[3];
    for (int k = 0; k < 3; k++) {
        stage *q = &S.q[k];
        ob[k] = full ? 0.0f : q->vb0;
        oc[k] = full ? 0.0f : q->vc0;
        float w = q->w;
        q->gb = 1.0f / r[rb[k]];
        q->gf = 1.0f / r[rf[k]];
        q->re = r[re[k]];
        q->gc = 1.0f / r[rc[k]];
        q->bcc = vcc * q->gc;
        float gcf0 = full ? 0.0f : q->gcf;
        q->gcf = (k ? g2 : 2.0f * FS_KHZ * (float)OSB) * r[cf[k]];
        solve_dc(q, k == 2 && !(ver & 8) ? 1.0f / (r[M_R19] + 100.0f + r[M_R18]) : 0.0f);   /* through the tone stack */
        move_state(&q->sf, gcf0, q->gcf, (q->vc0 - oc[k]) - (q->vb0 - ob[k]));
        float wdc = q->w;
        q->gl = 0.0f;
        q->nd = 0;
        /* input resistance of the base node, feedback taken at 500 Hz; the collector gain without its load */
        float ie = (q->vb0 - wdc) / q->re;
        if (!full)
            q->w = w;
        if (!(ie > 1e-4f))
            ie = 1e-4f;
        float gain = 1.0f / ((q->re + VT / ie) * (q->gc + q->gf));
        float yf = q->gf + 3.14159265f * r[cf[k]];
        q->rin = 1.0f / (q->gb + (1.0f + gain) * yf);
        q->vm = 0.5f / gain;
        if (k > 0) {
            int kind = (int)(clampf(p[k == 1 ? P_D1 : P_D2], 0.0f, 5.0f) + 0.5f);
            if (kind == 0)
                kind = 1;
            int was = !full && S.q[k].gd > 0.0f;
            float gd = kind == 5 ? 0.0f : g2 * r[k == 1 ? M_C6 : M_C9];
            if (kind != 5) {
                q->nd = 1;
                q->dk = sus_diodes[kind - 1][0];
                q->dl = sus_diodes[kind - 1][1];
                q->igd = 1.0f / gd;
                move_state(&q->sd, was ? q->gd : 0.0f, gd, was ? (q->vc0 - oc[k]) - (q->vb0 - ob[k]) : q->vc0 - q->vb0);
                if (!was)
                    q->d = 0.0f;
            }
            q->gd = gd;
        }
    }
    const float g2b = 2.0f * FS_KHZ * (float)OSB;
    float g1 = g2b * r[M_C1], g3 = g2b * r[M_C3], g4 = g2 * r[M_C4], g7 = g2 * r[M_C7], g4l = g2b * r[M_C4];
    float z = full ? 0.0f : 1.0f;
    move_state(&S.s1, z * S.g1, g1, -(S.q[0].vb0 - ob[0]));
    move_state(&S.s3, z * S.g3, g3, S.q[0].vc0 - oc[0]);
    move_state(&S.s4, z * S.g4, g4, -(S.q[1].vb0 - ob[1]));
    move_state(&S.s7, z * S.g7, g7, (S.q[1].vc0 - oc[1]) - (S.q[2].vb0 - ob[2]));
    move_state(&S.s4l, z * S.g4l, g4l, -(S.q[1].vb0 - ob[1]));
    move_state(&S.s7l, z * S.g7, g7, (S.q[1].vc0 - oc[1]) - (S.q[2].vb0 - ob[2]));
    S.g4l = g4l; S.i4l = 1.0f / g4l; S.r8 = r[M_R8]; S.r13 = r[M_R13];
    S.g1 = g1; S.g3 = g3; S.g4 = g4; S.g7 = g7;
    S.q[0].igci = 1.0f / g1;
    S.q[0].gi = 1.0f / (r[M_R1] + S.q[0].igci);
    S.q[1].igci = 1.0f / g4 + r[M_R8];       /* the Sustain pot's resistance is added in proc's constants */
    S.q[2].igci = 1.0f / g7;
    S.q[2].gi = 1.0f / (r[M_R13] + S.q[2].igci);

    /* tone stack nodes h (C10, R18), l (R19, C11), t (pot wiper, C12 into Q4's base), all relative to DC */
    S.bypass = ver & 8 ? 1.0f : 0.0f;
    float t = clampf(p[P_TONE], 0.0f, 100.0f) * 0.01f;
    float gh = 1.0f / (100.0f * (1.0f - t) + 0.001f), gl = 1.0f / (100.0f * t + 0.001f);
    float gt10 = g2 * r[M_C10], gt11 = g2 * r[M_C11], gt12 = g2 * r[M_C12];
    S.re4 = r[M_R23];
    S.rc4 = r[M_R24];
    S.vcc = vcc;
    float ibias = vcc / r[M_R22];
    float gb4 = 1.0f / r[M_R21] + 1.0f / r[M_R22];
    float lo = 0.0f, hi = 0.9f, ie = 0.0f;   /* Q4's operating point, by bisection on its vbe */
    for (int i = 0; i < 24; i++) {
        float w = 0.5f * (lo + hi);
        ie = fexp2(w * (IVT * L2E) + (IS_LOG2 + 0.00360224f));
        if ((ibias - ie * IBF) - gb4 * (w + S.re4 * ie) > 0.0f)
            lo = w;
        else
            hi = w;
    }
    S.w4 = full ? lo : S.w4;
    S.vb40 = lo + S.re4 * ie;
    S.rb4 = 1.0f / (gb4 + 1.0f / (400.0f * (S.re4 + VT / (ie + 1e-6f))));
    float g12 = 1.0f / (S.rb4 + 1.0f / gt12);
    S.g12 = g12;
    S.i12 = 1.0f / gt12;
    float vc4 = q4(S.vb40, 12);
    S.vc40 = vc4;
    float a00, a11, a22, h02, h12;
    S.g19 = 1.0f / r[M_R19];
    a00 = gt10 + 1.0f / r[M_R18] + gh;
    a11 = S.g19 + gt11 + gl;
    a22 = gh + gl + g12;
    h02 = -gh;
    h12 = -gl;
    /* inverse of [[a00 0 h02][0 a11 h12][h02 h12 a22]] */
    float det = 1.0f / (a00 * a11 * a22 - a00 * h12 * h12 - a11 * h02 * h02);
    S.m[0][0] = (a11 * a22 - h12 * h12) * det;
    S.m[0][1] = S.m[1][0] = h02 * h12 * det;
    S.m[0][2] = S.m[2][0] = -h02 * a11 * det;
    S.m[1][1] = (a00 * a22 - h02 * h02) * det;
    S.m[1][2] = S.m[2][1] = -h12 * a00 * det;
    S.m[2][2] = a00 * a11 * det;
    if (full) {
        S.sh = S.sl = S.st = 0.0f;
    } else {
        move_state(&S.sh, S.gt10, gt10, 0.0f);
        move_state(&S.sl, S.gt11, gt11, 0.0f);
        move_state(&S.st, S.gt12, gt12, 0.0f);
    }
    S.gt10 = gt10; S.gt11 = gt11; S.gt12 = gt12;
    float zt = S.bypass > 0.0f ? 0.5f : 1.0f / (1.0f / S.m[2][2] - g12);
    zt += S.i12;
    S.sat_q = 2.0f / zt;                             /* 2 i, i = drop / (zt || rb4) * rb4 / (zt + rb4) */
    zt = zt * S.rb4 / (zt + S.rb4);
    S.sat_k = 1.0f / (1.0f + zt / S.re4 + zt / S.rc4);
    S.sat_c = zt * (vcc - 0.05f) / S.rc4 * S.sat_k + 0.05f;
    /* what the tone network (linear) draws from Q3's collector: gl * x minus a part from its states */
    float gx = gt10 + S.g19 - (gt10 * gt10 * S.m[0][0] + 2.0f * gt10 * S.g19 * S.m[0][1] + S.g19 * S.g19 * S.m[1][1]);
    S.q[2].gl = S.bypass > 0.0f ? g12 : gx;
    S.idc3 = S.bypass > 0.0f ? 0.0f : S.q[2].vc0 / (r[M_R19] + 100.0f + r[M_R18]);
    /* C13 into the Volume pot, at the base rate */
    float c = 2.0f * FS_KHZ * r[M_C13] * (100.0f + S.rc4);
    S.hp_a = c / (1.0f + c) * 100.0f / (100.0f + S.rc4);
    S.hp_z = (c - 1.0f) / (c + 1.0f);
    set_sustain(p);
    set_volume(p);
}

/* Half-band filters: a pair of all-pass chains (polyphase IIR), nc sections each. */
static inline __attribute__((always_inline)) void hb_paths(float *restrict st, const float *restrict co, const int nc,
                                                           float a, float b, float *restrict o0, float *restrict o1)
{
#pragma GCC unroll 8
    for (int i = 0; i < nc; i++) {
        float ya = MA(co[2 * i], a - st[2 * i + 2], st[2 * i]);
        float yb = MA(co[2 * i + 1], b - st[2 * i + 3], st[2 * i + 1]);
        st[2 * i] = a;
        st[2 * i + 1] = b;
        a = ya;
        b = yb;
    }
    st[2 * nc] = a;
    st[2 * nc + 1] = b;
    *o0 = a;
    *o1 = b;
}

static inline __attribute__((always_inline)) void up2(float *restrict st, const float *co, const int nc, float *x, int n)
{
    for (int i = n - 1, k = 0; k < n; k++, i--)          /* spread first, in place, from the top */
        x[2 * i] = x[i];
    for (int i = 0; i < n; i++)
        hb_paths(st, co, nc, x[2 * i], x[2 * i], &x[2 * i], &x[2 * i + 1]);
}

static inline __attribute__((always_inline)) void down2(float *restrict st, const float *co, const int nc, float *x,
                                                        int n)
{
    for (int i = 0; i < n; i++) {
        float a, b;
        hb_paths(st, co, nc, x[2 * i + 1], x[2 * i], &a, &b);
        x[i] = 0.5f * (a + b);
    }
}

static void clear_filters(void)
{
    for (int l = 0; l < SUS_OS_LOG2; l++)
        for (int i = 0; i < 2 * HB_N + 2; i++)
            S.up[l][i] = S.dn[l][i] = 0.0f;
    S.i4c = S.i7c = 0.0f;
    S.hp_x = S.hp_y = 0.0f;
}

static void restart(const float *params)
{
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    design(params, 1);
    clear_filters();
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    restart(params);
}

/* C1, R1, Q1 and its load: C3, the Sustain pot, C4 and R8. Out: the open-circuit voltage at the pot's wiper. */
static __attribute__((noinline)) void run_booster(float *x, int n)
{
    live q = load_stage(&S.q[0]);
    const stage *c = &S.q[0];
    const float gi = q.gi, igci = c->igci, i3 = S.i3, i4 = S.i4l, gt = S.gtop, rs = S.rs;
    const float vbb = S.q[1].vb0, rin = S.q[1].rin, vm = S.q[1].vm;
    float s1 = S.s1, s3 = S.s3, s4 = S.s4l, i4c = S.i4c;
    for (int i = 0; i < n; i++) {
        float v3 = s3 * i3, e4 = MA(s4, i4, vbb), k4, gl, gi2;
        float vr = i4c * rin;
        if (vr < vm && vr > -vm) {
            q.itot = c->itots, q.kx = c->kxs, gl = c->gls, k4 = S.k4s, gi2 = S.gi2s;
        } else {
            q.itot = c->itot, q.kx = c->kx, gl = c->gl, k4 = S.k4, gi2 = S.gi2l;
            e4 += vr > 0.0f ? vm : -vm;
        }
        float gie = gi * MA(-s1, igci, x[i]);
        solve(&q, gie, gl * MA(e4, k4, v3), 0);
        s1 = MA(2.0f, MA(-gi, q.vb, gie), s1);
        float dv = q.vb + q.x - v3;
        float eth = gt * rs * dv;
        i4c = gi2 * (eth - e4);
        s3 = MA(2.0f * gt, dv - MA(-i4c, rs, eth), s3);
        s4 = MA(2.0f, i4c, s4);
        x[i] = eth;
    }
    S.s1 = s1;
    S.s3 = s3;
    S.s4l = s4;
    S.i4c = i4c;
    store_stage(&S.q[0], &q);
}

/* C4, R8, Q2 with its diodes, loaded by R13 and C7. Out: Q2's collector. */
static inline __attribute__((always_inline)) void run_clip2(float *x, int n, const int diodes)
{
    live q = load_stage(&S.q[1]);
    const stage *c = &S.q[1];
    const float gi = q.gi, i4 = S.i4, i7 = S.q[2].igci, vb3 = S.q[2].vb0, rin = S.q[2].rin, vm = S.q[2].vm;
    float s4 = S.s4, s7 = S.s7l, i7c = S.i7c;
    for (int i = 0; i < n; i++) {
        float gie = gi * MA(-s4, i4, x[i]);
        float e7 = MA(s7, i7, vb3), gl, vr = i7c * rin;
        if (vr < vm && vr > -vm) {
            q.itot = c->itots, q.kx = c->kxs, gl = c->gls;
        } else {
            q.itot = c->itot, q.kx = c->kx, gl = c->gl;
            e7 += vr > 0.0f ? vm : -vm;
        }
        solve(&q, gie, gl * e7, diodes);
        s4 = MA(2.0f, MA(-gi, q.vb, gie), s4);
        float vc = q.vb + q.x;
        i7c = gl * (vc - e7);
        s7 = MA(2.0f, i7c, s7);
        x[i] = vc;
    }
    S.s4 = s4;
    S.s7l = s7;
    S.i7c = i7c;
    store_stage(&S.q[1], &q);
}

/* C7, R13, Q3 with its diodes, into the tone network. Out: Q4's base voltage. The network's node voltages h, l, t are
 * its inverse matrix times (states + collector voltage times drive). */
static inline __attribute__((always_inline)) void run_clip3(float *x, int n, const int diodes, const int bypass)
{
    live q = load_stage(&S.q[2]);
    const float gi = q.gi, i7 = S.q[2].igci, gl = q.gl, vc0 = S.q[2].vc0;
    const float g10 = S.gt10, g19 = S.g19, g12 = S.g12, i12 = S.i12, g11 = S.gt11;
    const float m00 = S.m[0][0], m01 = S.m[0][1], m02 = S.m[0][2], m11 = S.m[1][1], m12 = S.m[1][2], m22 = S.m[2][2];
    const float dh = MA(m00, g10, m01 * g19), dl = MA(m01, g10, m11 * g19), dt = MA(m02, g10, m12 * g19);
    const float vb40 = S.vb40, rb4 = S.rb4, idc3 = S.idc3;
    float s7 = S.s7, sh = S.sh, sl = S.sl, st = S.st;
    for (int i = 0; i < n; i++) {
        float v12 = st * i12, h0 = 0.0f, l0 = 0.0f, t0 = 0.0f, gel;
        if (bypass) {
            gel = gl * (vc0 + v12);
        } else {
            float q2 = g12 * v12;
            h0 = MA(m02, q2, MA(m01, sl, -(m00 * sh)));
            l0 = MA(m12, q2, MA(m11, sl, -(m01 * sh)));
            t0 = MA(m22, q2, MA(m12, sl, -(m02 * sh)));
            gel = MA(gl, vc0, MA(g10, h0, MA(g19, l0, sh - idc3)));
        }
        float gie = gi * MA(-s7, i7, x[i]);
        solve(&q, gie, gel, diodes);
        s7 = MA(2.0f, MA(-gi, q.vb, gie), s7);
        float y = q.vb + q.x - vc0, vt = y;
        if (!bypass) {
            vt = MA(dt, y, t0);
            sh = MA(2.0f * g10, y - MA(dh, y, h0), -sh);
            sl = MA(2.0f * g11, MA(dl, y, l0), -sl);
        }
        float i12c = g12 * (vt - v12);
        st = MA(2.0f, i12c, st);
        x[i] = MA(i12c, rb4, vb40);
    }
    S.s7 = s7;
    S.sh = sh;
    S.sl = sl;
    S.st = st;
    store_stage(&S.q[2], &q);
}

static void run_clippers(float *x, int n)
{
    if (S.q[1].nd)
        run_clip2(x, n, 1);
    else
        run_clip2(x, n, 0);
    if (S.bypass > 0.0f) {
        if (S.q[2].nd)
            run_clip3(x, n, 1, 1);
        else
            run_clip3(x, n, 0, 1);
    } else {
        if (S.q[2].nd)
            run_clip3(x, n, 1, 0);
        else
            run_clip3(x, n, 0, 0);
    }
    S.qx = 0.0f;
    for (int i = 0; i < n; i++)
        x[i] = q4(x[i], 1) - S.vc40;
    S.st += S.qx * S.sat_q;
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key,
          const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0)
        return;
    int part = 0;
    for (int i = P_VER; i < NP; i++)
        part |= dsp_bits(params[i]) != dsp_bits(S.p[i]);
    part |= dsp_bits(params[P_TONE]) != dsp_bits(S.p[P_TONE]);
    if (part) {
        design(params, 0);
    } else {
        if (dsp_bits(params[P_SUS]) != dsp_bits(S.p[P_SUS]))
            set_sustain(params);
    }
    float vol0 = S.vol;
    set_volume(params);
    float dvol = (S.vol - vol0) / (float)n, vol = vol0;
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    S.its = 0;
    float *x = S.x;
    int m = n > NMAX ? NMAX : n;
    for (int i = 0; i < m; i++)
        x[i] = clampf(buf[2 * i], -8.0f, 8.0f) * SUS_VFS;
    up2(S.up[0], hb_coef, HB_N, x, m);
#if SUS_OS_LOG2 > 2
    up2(S.up[1], hb_coef2, HB_N2, x, 2 * m);
#endif
    run_booster(x, m * OSB);
#if SUS_OS_LOG2 > 1
    up2(S.up[SUS_OS_LOG2 - 1], hb_coef2, HB_N2, x, m * OSB);
#endif
    run_clippers(x, m * OS);
#if SUS_OS_LOG2 > 2
    down2(S.dn[2], hb_coef2, HB_N2, x, 4 * m);
#endif
#if SUS_OS_LOG2 > 1
    down2(S.dn[1], hb_coef2, HB_N2, x, 2 * m);
#endif
    down2(S.dn[0], hb_coef, HB_N, x, m);
    int bad = 0;
    float hx = S.hp_x, hy = S.hp_y;
    const float ha = S.hp_a, hz = S.hp_z;
    for (int i = 0; i < m; i++) {
        hy = MA(ha, x[i] - hx, hz * hy);
        hx = x[i];
        vol += dvol;
        float o = hy * vol;
        bad |= !(o < 1e4f && o > -1e4f);
        o = clampf(o, -8.0f, 8.0f);              /* safety: 18 dB over full scale */
        buf[2 * i] = o;
        buf[2 * i + 1] = o;
    }
    S.hp_x = hx;
    S.hp_y = hy;
    if (bad) {
        restart(params);
        for (uint32_t i = 0; i < 2u * n; i++)
            buf[i] = 0.0f;
    }
}
