/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Amps (AMP slot) learned from captures: a small recurrent network (LSTM with the input gate tied to the forget gate) that has the amp's Gain as an input, so one voice covers a whole knob's travel.
 * the tables are not in the repository. Around the network: input trim,
 * an equaliser behind it (the amp's own tone controls stand where they stood when it was captured), presence, depth, volume. */
#include "../sdk/fx.h"
#define A2QUICK 1
#ifdef CAPTURE
#undef A2QUICK
#define A2QUICK 4250                                                /* floats, 17 KB */
static float *a2_quick(void);
#include "capture.h"
#else
#include NETS
#define NET(v) (&net[v])
typedef __typeof__(net[0]) net_t;
#endif
enum { P_VOICE, P_GAIN,
#ifdef MASTER
    P_MASTER,
#endif
    P_INPUT, P_BASS, P_MID, P_TREBLE, P_PRES, P_DEPTH, P_VOL, NK };
#ifdef MASTER
#define MV(p) k01((p)[P_MASTER])
#else
#define MV(p) 0.0f
#endif
#define GR (3 * HU)                                                  /* gates: forget, cell input, output; the input gate is 1 - forget; in a slim voice the output gate sees no unit but its own (WR: the most groups of rows with full weights in this module) */
#if HU == 12
#define UNITS 12                                                    /* HU is the module's largest network; a voice may have a smaller one */
#else
#define UNITS NET(S.voice)->hu
#endif
#define NT 512
static OWNRAM union { struct { float th[NT][2], tg[NT][2], sg[NT][2]; } t; float a2[A2QUICK]; } fast;                 /* the tables; while an A2 capture plays, its data (a2.h) */
#define th fast.t.th
#define tg fast.t.tg
#define sg fast.t.sg
                            /* tanh from -8 to 8 and the gate curve from -16 to 16, as straight lines a + b x, x in table steps; tg: 32 tanh, the cells are kept in table steps */
static OWNRAM float fir[NFIR], Wq[WR * HU * HU], wd[HU], bx[2 * GR], wo[HU];        /* two numbers a cycle, where the code memory gives one and only between the code's own reads */
#ifdef CAPTURE
static float *a2_quick(void) { return fast.a2; }
#endif
#define STEP(r) ((r) / H == 1 ? 32.0f : 16.0f)                      /* table steps per unit */
static OWNRAM struct { float h[HU], c[HU], z[5][2], dc, par[8], x[NFIR + N], fade; } ST;
static struct { int voice, clean, wait, tab; float set[2], eq[5]; bq_t f[5]; } S;

/* The gates' sums arrive in table steps (the weights carry the factor). A look-up is: whole part below, cut to the table's -256..255, then a + b x with that piece's own line,
 * so neither the fraction nor a cut of x itself is needed (the end pieces are level). LOOK4: s0-s3 -> s4-s7, table in %[t]; also uses r2-r5, s8-s11 */
_Static_assert(HU == 12 || HU == 16, "the inner loops keep twelve or sixteen units in registers");
#ifdef __arm__
#define LOOK4 "vcvtm.s32.f32 s4, s0\n vcvtm.s32.f32 s5, s1\n vcvtm.s32.f32 s6, s2\n vcvtm.s32.f32 s7, s3\n vmov r2, r3, s4, s5\n vmov r4, r5, s6, s7\n" \
    "ssat r2, #9, r2\n ssat r3, #9, r3\n ssat r4, #9, r4\n ssat r5, #9, r5\n" \
    "add r2, %[t], r2, lsl #3\n add r3, %[t], r3, lsl #3\n add r4, %[t], r4, lsl #3\n add r5, %[t], r5, lsl #3\n" \
    "vldr s4, [r2]\n vldr s8, [r2, #4]\n vldr s5, [r3]\n vldr s9, [r3, #4]\n vldr s6, [r4]\n vldr s10, [r4, #4]\n vldr s7, [r5]\n vldr s11, [r5, #4]\n" \
    "vfma.f32 s4, s0, s8\n vfma.f32 s5, s1, s9\n vfma.f32 s6, s2, s10\n vfma.f32 s7, s3, s11\n"          /* first all loads, two a cycle, then all sums: a load behind a VFMA waits three cycles */
#else
INL float look(float u, const float (*t)[2])
{
    int i = u >= 255.0f ? 255 : u < -256.0f ? -256 : (int)(u + 256.0f) - 256;
    if (i > -256 && i < 255)
        i -= (float)i > u, i += (float)(i + 1) <= u;                /* the whole number below */
    return MA(u, t[i][1], t[i][0]);
}
#endif
/* a = curve(base + wx x + W h); b: base and wx in turn, four each; tb: one table per gate */
#ifdef __arm__
static __attribute__((noinline)) void rows12(const float *restrict b, const float *restrict w, const float *restrict h, float x, float *restrict a, const float (*const *tb)[2], const float *e)
{
    const float *t;
    int c;
#define ROW3(p, q, r) "vldmia %[w]!, {s4-s15}\n vfma.f32 s0, s4, " p "\n vfma.f32 s1, s5, " p "\n vfma.f32 s2, s6, " p "\n vfma.f32 s3, s7, " p \
    "\n vfma.f32 s0, s8, " q "\n vfma.f32 s1, s9, " q "\n vfma.f32 s2, s10, " q "\n vfma.f32 s3, s11, " q \
    "\n vfma.f32 s0, s12, " r "\n vfma.f32 s1, s13, " r "\n vfma.f32 s2, s14, " r "\n vfma.f32 s3, s15, " r "\n"
    __asm__ volatile(
        "vmov.f32 s28, %[x]\n vldmia %[h], {s16-s27}\n"
        "1: ldr %[t], [%[tb]], #4\n mov %[c], #3\n"
        "2: vldmia %[b]!, {s0-s7}\n vfma.f32 s0, s4, s28\n vfma.f32 s1, s5, s28\n vfma.f32 s2, s6, s28\n vfma.f32 s3, s7, s28\n"
        ROW3("s16", "s17", "s18") ROW3("s19", "s20", "s21") ROW3("s22", "s23", "s24") ROW3("s25", "s26", "s27")
        LOOK4 "vstmia %[a]!, {s4-s7}\n subs %[c], #1\n bne 2b\n cmp %[a], %[e]\n bne 1b\n"
        : [a] "+r"(a), [w] "+r"(w), [b] "+r"(b), [tb] "+r"(tb), [x] "+t"(x), [t] "=&r"(t), [c] "=&r"(c) : [h] "r"(h), [e] "r"(e)
        : "cc", "memory", "r2", "r3", "r4", "r5", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16", "s17", "s18", "s19", "s20", "s21", "s22", "s23", "s24", "s25", "s26", "s27", "s28");
}
#if HU == 16
/* the same with sixteen units: they fill s16-s31, x waits in h's register */
static __attribute__((noinline)) void rows16(const float *restrict b, const float *restrict w, const float *restrict h, float x, float *restrict a, const float (*const *tb)[2], const float *e)
{
    const float *t;
    int c;
    __asm__ volatile(
        "vldmia %[h], {s16-s31}\n vmov %[h], %[x]\n"
        "1: ldr %[t], [%[tb]], #4\n mov %[c], #4\n"
        "2: vldmia %[b]!, {s0-s7}\n vmov s8, %[h]\n vfma.f32 s0, s4, s8\n vfma.f32 s1, s5, s8\n vfma.f32 s2, s6, s8\n vfma.f32 s3, s7, s8\n"
        ROW3("s16", "s17", "s18") ROW3("s19", "s20", "s21") ROW3("s22", "s23", "s24") ROW3("s25", "s26", "s27") ROW3("s28", "s29", "s30")
        "vldmia %[w]!, {s4-s7}\n vfma.f32 s0, s4, s31\n vfma.f32 s1, s5, s31\n vfma.f32 s2, s6, s31\n vfma.f32 s3, s7, s31\n"
        LOOK4 "vstmia %[a]!, {s4-s7}\n subs %[c], #1\n bne 2b\n cmp %[a], %[e]\n bne 1b\n"
        : [a] "+r"(a), [w] "+r"(w), [b] "+r"(b), [tb] "+r"(tb), [h] "+r"(h), [x] "+t"(x), [t] "=&r"(t), [c] "=&r"(c) : [e] "r"(e)
        : "cc", "memory", "r2", "r3", "r4", "r5", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16", "s17", "s18", "s19", "s20", "s21", "s22", "s23", "s24", "s25", "s26", "s27", "s28", "s29", "s30", "s31");
}
INL void rows(int H, const float *b, const float *w, const float *h, float x, float *a, const float (*const *tb)[2], const float *e)
{
    if (H == 16)
        rows16(b, w, h, x, a, tb, e);
    else
        rows12(b, w, h, x, a, tb, e);
}
#else
#define rows(H, ...) rows12(__VA_ARGS__)
#endif
#else
static void rows(int H, const float *restrict b, const float *restrict w, const float *restrict h, float x, float *restrict a, const float (*const *tb)[2], const float *e)
{
    for (int r = 0; a + r < e; r += 4, b += 8, w += 4 * H)
        for (int k = 0; k < 4; k++) {
            float s = MA(b[k + 4], x, b[k]);
            for (int j = 0; j < H; j++)
                s = MA(w[4 * j + k], h[j], s);
            a[r + k] = look(s, tb[r / H]);
        }
}
#endif
/* the output gate: a = curve(base + wx x + d h), unit by unit */
INL void own(int H, const float *restrict b, const float *restrict d, const float *restrict h, float x, float *restrict a, const float (*t)[2])
{
#ifdef __arm__
    const float *e = a + H;
    __asm__ volatile("1: vldmia %[b]!, {s0-s7}\n vldmia %[d]!, {s8-s11}\n vldmia %[h]!, {s12-s15}\n"
        "vfma.f32 s0, s4, %[x]\n vfma.f32 s1, s5, %[x]\n vfma.f32 s2, s6, %[x]\n vfma.f32 s3, s7, %[x]\n"
        "vfma.f32 s0, s8, s12\n vfma.f32 s1, s9, s13\n vfma.f32 s2, s10, s14\n vfma.f32 s3, s11, s15\n"
        LOOK4 "vstmia %[a]!, {s4-s7}\n cmp %[a], %[e]\n bne 1b\n"
        : [a] "+r"(a), [b] "+r"(b), [d] "+r"(d), [h] "+r"(h) : [x] "t"(x), [e] "r"(e), [t] "r"(t)
        : "cc", "memory", "r2", "r3", "r4", "r5", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15");
#else
    for (int r = 0; r < H; r += 4, b += 8)
        for (int k = 0; k < 4; k++)
            a[r + k] = look(MA(d[r + k], h[r + k], MA(b[k + 4], x, b[k])), t);
#endif
}
/* c = g + f (c - g);  h = tanh(c) o;  -> s + sum of o's weights times h.  a: f, g, o */
INL float cells(int H, const float *restrict a, float *restrict c, float *restrict h, const float *restrict o, float s, const float (*t)[2])
{
#ifdef __arm__
    const float *g = a + H, *v = a + 2 * H, *e = c + H;
    __asm__ volatile("vmov.f32 s16, %[s]\n vmov.f32 s17, #0.5\n vsub.f32 s17, s17, s17\n vmov.f32 s18, s17\n vmov.f32 s19, s17\n"
        "1: vldmia %[g]!, {s0-s3}\n vldmia %[c], {s8-s11}\n vldmia %[a]!, {s12-s15}\n"
        "vsub.f32 s8, s8, s0\n vsub.f32 s9, s9, s1\n vsub.f32 s10, s10, s2\n vsub.f32 s11, s11, s3\n"
        "vfma.f32 s0, s8, s12\n vfma.f32 s1, s9, s13\n vfma.f32 s2, s10, s14\n vfma.f32 s3, s11, s15\n vstmia %[c]!, {s0-s3}\n"
        LOOK4 "vldmia %[v]!, {s8-s11}\n vldmia %[o]!, {s12-s15}\n"
        "vmul.f32 s4, s4, s8\n vmul.f32 s5, s5, s9\n vmul.f32 s6, s6, s10\n vmul.f32 s7, s7, s11\n vstmia %[h]!, {s4-s7}\n"
        "vfma.f32 s16, s4, s12\n vfma.f32 s17, s5, s13\n vfma.f32 s18, s6, s14\n vfma.f32 s19, s7, s15\n cmp %[c], %[e]\n bne 1b\n"
        "vadd.f32 s16, s16, s17\n vadd.f32 s18, s18, s19\n vadd.f32 %[s], s16, s18\n"
        : [a] "+r"(a), [c] "+r"(c), [g] "+r"(g), [v] "+r"(v), [h] "+r"(h), [o] "+r"(o), [s] "+t"(s) : [e] "r"(e), [t] "r"(t)
        : "cc", "memory", "r2", "r3", "r4", "r5", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16", "s17", "s18", "s19");
#else
    float q[4] = { s, 0.0f, 0.0f, 0.0f };
    for (int j = 0; j < H; j++) {
        c[j] = MA(c[j] - a[H + j], a[j], a[H + j]);
        h[j] = look(c[j], t) * a[2 * H + j];
        q[j & 3] = MA(o[j], h[j], q[j & 3]);
    }
    s = (q[0] + q[1]) + (q[2] + q[3]);
#endif
    return s;
}

static void bias(void)                                              /* the knobs are constant inputs: they only shift each gate */
{
    const net_t *q = NET(S.voice);
    float a = q->lo[0] + (q->hi[0] - q->lo[0]) * S.set[0], b = q->lo[1] + (q->hi[1] - q->lo[1]) * S.set[1];
    const int H = UNITS;
    for (int r = 0; r < 3 * H; r++)
        bx[r / 4 * 8 + r % 4] = STEP(r) * (q->kb * (float)q->b[r] + a * q->ki[1] * (float)q->in[1][r] + b * q->ki[2] * (float)q->in[2][r]);
}
static __attribute__((noinline)) void tables(void)
{
    float was = -1.0f;                                              /* tanh(-8) is -1 to seven digits */
    for (int i = 0; i < NT; i++) {
        float x = (float)i - 256.0f, e = dsp_exp2((x + 1.0f) * (1.0f / 32.0f) * 2.0f * 1.44269504f), v = i == NT - 1 ? was : (e - 1.0f) / (e + 1.0f), b = i ? v - was : 0.0f, a = was - b * x;
        th[i][0] = a, th[i][1] = b, tg[i][0] = 32.0f * a, tg[i][1] = 32.0f * b, sg[i][0] = MA(0.5f, a, 0.5f), sg[i][1] = 0.5f * b;
        was = i ? v : was;
    }
}
static void voice(int v)
{
#ifdef CAPTURE
    const a2_t *big = A2OF(v);
    A2.on = big != 0;
    if (big) {
        S.voice = v;
        zero((float *)(void *)&as_net, sizeof(as_net) / 4);
        as_net.level = big->level, as_net.one = 1, as_net.hu = 12, as_net.rows = 2;
        for (int i = 0; i < 9; i++)
            as_net.make[i] = big->make[i];
        S.tab = 0;
        a2_bind(big);
        zero(ST.x, NFIR);
        S.wait = 2;
        ST.fade = 0.0f;
        return;
    }
#endif
    if (!S.tab)
        tables(), S.tab = 1;
    const net_t *q = NET(v);
    S.voice = v;
    const int H = UNITS;
    for (int j = 0; j < H; j++)
        wd[j] = 16.0f * q->kd * (float)q->d[j];
    for (int r = 0, i = 0; r < q->rows * H; r += 4)
        for (int j = 0; j < H; j++)
            for (int k = 0; k < 4; k++, i++)
                Wq[i] = STEP(r) * q->kw[r + k] * (float)q->w[i];
    for (int r = 0; r < 3 * H; r++)
        bx[r / 4 * 8 + r % 4 + 4] = STEP(r) * q->ki[0] * (float)q->in[0][r];
    for (int j = 0; j < H; j++)
        wo[j] = q->ko * (float)q->o[j];
    for (int k = 0; k < NFIR; k++)
        fir[k] = q->fir[NFIR - 1 - k];
    zero(ST.h, 2 * HU);
    zero(ST.x, NFIR);
    S.wait = 24;                                                    /* the network finds its resting point while muted */
    ST.fade = 0.0f;
    bias();
}
static void aim(const float *p, float *q)
{
    const net_t *t = NET(S.voice);
    float u = k01(p[P_GAIN]) * 8.0f;
#ifdef CAPTURE
    float g = !t->one ? 0.0f : u < 4.0f ? u * 10.0f - 40.0f : u * 5.0f - 20.0f, w = t->one ? g * 0.2f + 4.0f : u;     /* one capture only: Gain drives its input, from 40 dB less than it was made with (0) to 20 dB more (100); what that adds in loudness was measured down to 20 dB less and is taken back; below, the line goes on */
#else
    float g = u < 4.0f ? MA(u * 0.25f, t->drive[1] - t->drive[0], t->drive[0]) : MA(u * 0.25f - 1.0f, t->drive[2] - t->drive[1], t->drive[1]), w = u;     /* one capture only: Gain drives its input; what that adds in loudness was measured and is taken back */
#endif
    int i = w < 0.0f ? 0 : w < 7.0f ? (int)w : 7;
    float m = MA(w - (float)i, t->make[i + 1] - t->make[i], t->make[i]);
    q[0] = db2lin(clampf(p[P_INPUT], -20.0f, 20.0f) + g), q[1] = db2lin(clampf(p[P_VOL], 0.0f, 100.0f) * 0.4f - 20.0f + m);
    q[1] *= p[P_VOL] < 1.0f ? 0.0f : 1.0f;
}
static void eq(const float *p, int all)
{
    static const float hz[5] = { 85.0f, 130.0f, 650.0f, 2600.0f, 5200.0f }, wd[5] = { 0.9f, 0.6f, 0.55f, 0.6f, 0.6f }, sp[5] = { 0.16f, 0.24f, 0.24f, 0.24f, 0.2f };
    static const uint8_t kn[5] = { P_DEPTH, P_BASS, P_MID, P_TREBLE, P_PRES };
    for (int i = 0; i < 5; i++) {
        float to = (clampf(p[kn[i]], 0.0f, 100.0f) - (i == 0 || i == 4 ? 0.0f : 50.0f)) * sp[i] * (i == 0 || i == 4 ? 0.6f : 1.0f), d = to - S.eq[i];
        if (all || d != 0.0f) {
            S.eq[i] = all || (d < 0.02f && d > -0.02f) ? to : MA(0.12f, d, S.eq[i]);
            bq_peak(&S.f[i], hz[i], wd[i], S.eq[i], FS);
        }
    }
}
static int voice_of(const float *p) { return (int)(clampf(p[P_VOICE], 1.0f, NV) + 0.5f) - 1; }
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
#ifdef CAPTURE
    fetch();
    a2_start();
#endif
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    S.set[0] = k01(params[P_GAIN]), S.set[1] = MV(params);
    S.tab = 0;
    voice(voice_of(params));
    aim(params, ST.par);
    eq(params, 1);
    S.clean = 1;
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            voice(S.voice), S.clean = 1;
        return;
    }
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f)) {
        ctl(params, 0);
        S.clean = 0;
    }
    float to[2] = { k01(params[P_GAIN]), MV(params) };
    float sd[2];
    int ch = 0;
    for (int i = 0; i < 2; i++) {
        float d = to[i] - S.set[i];
        ch |= d != 0.0f;
        to[i] = d < 1e-3f && d > -1e-3f ? to[i] : S.set[i] + clampf(0.12f * d, -0.01f, 0.01f);   /* a full sweep takes 0.15 s, in steps of 8 samples: no click */
        sd[i] = (to[i] - S.set[i]) * 0.125f;
    }
    float f0 = ST.fade, f1;
    if (voice_of(params) != S.voice) {
        f1 = MA(0.4f, -f0, f0);
        if (f1 < 0.01f)
            f1 = 0.0f;
        if (f0 <= 0.01f)
            voice(voice_of(params)), f0 = f1 = 0.0f;
    } else if (S.wait > 0)
        S.wait--, f1 = f0;
    else
        f1 = f0 > 0.999f ? 1.0f : MA(0.2f, 1.0f - f0, f0);
    ST.fade = f1;
    eq(params, 0);
    float q[2], o[2], d[2];
    aim(params, q);
    for (int i = 0; i < 2; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.1f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    const net_t *nt = NET(S.voice);
    static float y[N], a[GR];
    const float (*const tb[3])[2] = { sg + 256, tg + 256, sg + 256 };
    const int slim = nt->rows == 2;
    float *restrict h = ST.h, *restrict c = ST.c, dc = ST.dc;
    const int H = UNITS;
#ifdef CAPTURE
    if (A2.on) {                                                    /* a NAM A2 capture: Gain is its input's level */
        float x[N], m = 0.0f;
        for (int i = 0; i < N; i++)
            x[i] = clampf(buf[2 * i] * o[0], -4.0f, 4.0f), o[0] += d[0];
        a2_run(A2OF(S.voice), x, y);
        for (int i = 0; i < N; i++)
            m = MA(y[i], y[i], m);
        if (!(m < 1e6f)) {                                          /* it cannot run away by itself; whatever did this is out after a new start */
            a2_quiet();
            zero(y, N);
        }
        S.set[0] = to[0];
    } else
#endif
    {
        for (int i = 0; i < N; i++) {
            if (ch && !(i & 7)) {
                for (int j = 0; j < 2; j++)
                    S.set[j] = i == N - 8 ? to[j] : S.set[j] + sd[j];
                bias();
            }
            float x = clampf(buf[2 * i] * o[0], -4.0f, 4.0f), s = MA(nt->dry, x, nt->ob);
            rows(H, bx, Wq, h, x, a, tb, a + nt->rows * H);
            if (slim)
                own(H, bx + 4 * H, wd, h, x, a + 2 * H, sg + 256);
            ST.x[NFIR + i] = cells(H, a, c, h, wo, s, th + 256);
            o[0] += d[0];
        }
        for (int i = 0; i < N; i += 4)
            dot4(fir, &ST.x[i + 1], NFIR, &y[i]);
        for (int i = 0; i < NFIR; i++) {
            ST.x[i] = ST.x[i + N];
            __asm__ volatile("" : : "r"(&ST.x[i]) : "memory");
        }
    }
    for (int k = 0; k < 5; k++)
        if (S.eq[k] != 0.0f)
            bq_block(&S.f[k], ST.z[k], y, N);
        else
            ST.z[k][0] = ST.z[k][1] = 0.0f;                         /* flat: it would pass the sound unchanged */
    float df = (f1 - f0) * (1.0f / N), lv = nt->level;
    for (int i = 0; i < N; i++) {
        dc = MA(0.0012f, y[i] - dc, dc);
        buf[2 * i] = buf[2 * i + 1] = clampf((y[i] - dc) * lv * o[1] * f0, -8.0f, 8.0f);
        o[1] += d[1], f0 += df;
    }
    ST.dc = dc;
}
