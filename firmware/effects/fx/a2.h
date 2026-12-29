/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* NAM "A2" captures as they are, their Lite network: a WaveNet of 23 layers with 3 channels, 1871 weights. Our own code.
 * One layer: z = b + m in + sum over taps W[t] u(n - d (k-1-t)); a = z or .01 z below zero; the head collects a; the next layer gets u + L a + l. At the end 16 taps over the head's three channels.
 * The network belongs to 48 kHz: 64 samples become 69 or 70 and come back, 24 taps each way, half a millisecond together.
 * Each layer keeps its past in a ring whose first A2B samples stand once more behind its end, so every tap reads one straight run. Rings and weights lie in the slot's fast memory (about 128 KB). */
#define A2_MAGIC 0x3132414Fu                                                                     /* "OA21" */
#define A2W 1871
#define A2L 23
#define A2B 70                                                                                   /* samples of a block at 48 kHz, at most */
typedef struct { uint32_t magic, size, sum, from; char name[24]; float level, make[9], w[A2W]; } a2_t;
_Static_assert(sizeof(a2_t) == 7564, "editor/a2.js writes this layout");
static const uint8_t a2k[A2L] = { 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 15, 15, 6, 6, 6, 6, 6, 6, 6 }, a2d[A2L] = { 1, 3, 7, 17, 41, 101, 239, 1, 3, 7, 17, 41, 101, 239, 1, 13, 1, 3, 7, 17, 41, 101, 239 };
#define A2Z (3 * (A2B + 2))
#define A2SUM (3 * (15 + A2B + 1))
#define A2RING (3 * (6331 + A2L * 2 * A2B) - 3747)                                              /* the rest, the shortest rings, lies in the data memory */
enum { RT = 24, RP = 64 };                                                                       /* rate change: taps, places between two samples */
typedef struct { float l[10]; const float *w; float *u; int len; } layer_t;                      /* l: L by columns, then .01; w: two taps and b, m, then the other taps by twos */
static struct { layer_t l[A2L]; float w[(21 * 6 + 2 * 16) * 9 + A2L * 6], ring[A2RING], *z, *sum, rest[3 * (A2B + 1)], head[48], hb, scale, fir[(RP + 1) * RT], up[RT + N], dn[RT + 3 + A2B]; int at[A2L], tu, td, on; } A2;

/* y += W1 x1 + W2 x2 for n samples of three channels; w: by columns, first W1. Two samples at a time: six sums that do not wait for each other, and half the loads that stand behind a VFMA. If n is odd, one more is worked out than asked for */
static __attribute__((noinline)) void a2_taps(const float *w, const float *restrict x1, const float *restrict x2, float *restrict y, int n)
{
#ifdef __arm__
    __asm__ volatile("vldmia %[w], {s14-s31}\n .p2align 3\n 1: vldmia %[y], {s0-s5}\n vldmia %[a]!, {s6-s11}\n"
        "vfma.f32 s0, s14, s6\n vfma.f32 s1, s15, s6\n vfma.f32 s2, s16, s6\n vfma.f32 s3, s14, s9\n vfma.f32 s4, s15, s9\n vfma.f32 s5, s16, s9\n vfma.f32 s0, s17, s7\n vfma.f32 s1, s18, s7\n vfma.f32 s2, s19, s7\n vfma.f32 s3, s17, s10\n vfma.f32 s4, s18, s10\n vfma.f32 s5, s19, s10\n vfma.f32 s0, s20, s8\n vfma.f32 s1, s21, s8\n vfma.f32 s2, s22, s8\n vfma.f32 s3, s20, s11\n vfma.f32 s4, s21, s11\n vfma.f32 s5, s22, s11\n "
        "vldmia %[b]!, {s6-s11}\n subs %[n], %[n], #2\n"
        "vfma.f32 s0, s23, s6\n vfma.f32 s1, s24, s6\n vfma.f32 s2, s25, s6\n vfma.f32 s3, s23, s9\n vfma.f32 s4, s24, s9\n vfma.f32 s5, s25, s9\n vfma.f32 s0, s26, s7\n vfma.f32 s1, s27, s7\n vfma.f32 s2, s28, s7\n vfma.f32 s3, s26, s10\n vfma.f32 s4, s27, s10\n vfma.f32 s5, s28, s10\n vfma.f32 s0, s29, s8\n vfma.f32 s1, s30, s8\n vfma.f32 s2, s31, s8\n vfma.f32 s3, s29, s11\n vfma.f32 s4, s30, s11\n vfma.f32 s5, s31, s11\n "
        "vstmia %[y]!, {s0-s5}\n bgt 1b\n"
        : [a] "+r"(x1), [b] "+r"(x2), [y] "+r"(y), [n] "+r"(n) : [w] "r"(w)
        : "cc", "memory", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s14", "s15", "s16", "s17", "s18", "s19", "s20", "s21", "s22", "s23", "s24", "s25", "s26", "s27", "s28", "s29", "s30", "s31");
#else
    for (; n > 0; n--, x1 += 3, x2 += 3, y += 3)
        for (int c = 0; c < 3; c++) {
            float s = y[c];
            for (int i = 0; i < 3; i++)
                s = MA(w[3 * i + c], x1[i], s);
            for (int i = 0; i < 3; i++)
                s = MA(w[9 + 3 * i + c], x2[i], s);
            y[c] = s;
        }
#endif
}
/* bias and input: y = b + m in; w: b, then m */
static __attribute__((noinline)) void a2_first(const float *w, const float *restrict in, float *restrict y, int n)
{
#ifdef __arm__
    __asm__ volatile("vldmia %[w], {s14-s19}\n .p2align 3\n 1: vldmia %[i]!, {s6-s7}\n vmov.f32 s0, s14\n vmov.f32 s1, s15\n vmov.f32 s2, s16\n vmov.f32 s3, s14\n vmov.f32 s4, s15\n vmov.f32 s5, s16\n subs %[n], %[n], #2\n"
        "vfma.f32 s0, s17, s6\n vfma.f32 s1, s18, s6\n vfma.f32 s2, s19, s6\n vfma.f32 s3, s17, s7\n vfma.f32 s4, s18, s7\n vfma.f32 s5, s19, s7\n vstmia %[y]!, {s0-s5}\n bgt 1b\n"
        : [i] "+r"(in), [y] "+r"(y), [n] "+r"(n) : [w] "r"(w)
        : "cc", "memory", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s14", "s15", "s16", "s17", "s18", "s19");
#else
    for (; n > 0; n--, in++, y += 3)
        for (int c = 0; c < 3; c++)
            y[c] = __builtin_fmaf(w[3 + c], *in, w[c]);
#endif
}
/* a = curve(z); sum += a; v = u + L a. The constant l each layer adds is taken out of what flows on and put into the later layers' b (a2_bind) */
static __attribute__((noinline)) void a2_next(const float *l, const float *restrict z, float *restrict sum, const float *restrict u, float *restrict v, int n)
{
#ifdef __arm__
    if (n > 1)
        __asm__ volatile("vldmia %[l], {s18-s27}\n .p2align 3\n 1: vldmia %[z]!, {s0-s5}\n vldmia %[s], {s6-s11}\n subs %[n], %[n], #2\n"
            "vmul.f32 s12, s0, s27\n vmul.f32 s13, s1, s27\n vmul.f32 s14, s2, s27\n vmul.f32 s15, s3, s27\n vmul.f32 s16, s4, s27\n vmul.f32 s17, s5, s27\n"
            "vmaxnm.f32 s0, s0, s12\n vmaxnm.f32 s1, s1, s13\n vmaxnm.f32 s2, s2, s14\n vmaxnm.f32 s3, s3, s15\n vmaxnm.f32 s4, s4, s16\n vmaxnm.f32 s5, s5, s17\n vldmia %[u]!, {s12-s17}\n"
            "vadd.f32 s6, s6, s0\n vadd.f32 s7, s7, s1\n vadd.f32 s8, s8, s2\n vadd.f32 s9, s9, s3\n vadd.f32 s10, s10, s4\n vadd.f32 s11, s11, s5\n vstmia %[s]!, {s6-s11}\n"
            "vfma.f32 s12, s18, s0\n vfma.f32 s13, s19, s0\n vfma.f32 s14, s20, s0\n vfma.f32 s15, s18, s3\n vfma.f32 s16, s19, s3\n vfma.f32 s17, s20, s3\n vfma.f32 s12, s21, s1\n vfma.f32 s13, s22, s1\n vfma.f32 s14, s23, s1\n vfma.f32 s15, s21, s4\n vfma.f32 s16, s22, s4\n vfma.f32 s17, s23, s4\n"
            "vfma.f32 s12, s24, s2\n vfma.f32 s13, s25, s2\n vfma.f32 s14, s26, s2\n vfma.f32 s15, s24, s5\n vfma.f32 s16, s25, s5\n vfma.f32 s17, s26, s5\n vstmia %[v]!, {s12-s17}\n cmp %[n], #1\n bgt 1b\n"
            : [z] "+r"(z), [s] "+r"(sum), [u] "+r"(u), [v] "+r"(v), [n] "+r"(n) : [l] "r"(l)
            : "cc", "memory", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16", "s17", "s18", "s19", "s20", "s21", "s22", "s23", "s24", "s25", "s26", "s27");
    if (n == 1)
        __asm__ volatile("vldmia %[l], {s18-s27}\n .p2align 3\n 1: vldmia %[z]!, {s0-s2}\n vldmia %[s], {s6-s8}\n vmul.f32 s3, s0, s27\n vmul.f32 s4, s1, s27\n vmul.f32 s5, s2, s27\n vmaxnm.f32 s0, s0, s3\n vmaxnm.f32 s1, s1, s4\n vmaxnm.f32 s2, s2, s5\n"
        "vldmia %[u]!, {s3-s5}\n vadd.f32 s6, s6, s0\n vadd.f32 s7, s7, s1\n vadd.f32 s8, s8, s2\n vstmia %[s]!, {s6-s8}\n subs %[n], %[n], #1\n"
        "vfma.f32 s3, s18, s0\n vfma.f32 s4, s19, s0\n vfma.f32 s5, s20, s0\n vfma.f32 s3, s21, s1\n vfma.f32 s4, s22, s1\n vfma.f32 s5, s23, s1\n vfma.f32 s3, s24, s2\n vfma.f32 s4, s25, s2\n vfma.f32 s5, s26, s2\n vstmia %[v]!, {s3-s5}\n bne 1b\n"
        : [z] "+r"(z), [s] "+r"(sum), [u] "+r"(u), [v] "+r"(v), [n] "+r"(n) : [l] "r"(l)
        : "cc", "memory", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s18", "s19", "s20", "s21", "s22", "s23", "s24", "s25", "s26", "s27");
#else
    for (; n; n--, z += 3, sum += 3, u += 3, v += 3) {
        float a[3];
        for (int c = 0; c < 3; c++)
            a[c] = z[c] > 0.0f ? z[c] : z[c] * l[9], sum[c] += a[c];
        for (int c = 0; c < 3; c++)
            v[c] = MA(l[6 + c], a[2], MA(l[3 + c], a[1], MA(l[c], a[0], u[c])));
    }
#endif
}
/* sum of n products, n a multiple of 12; four sums side by side */
static __attribute__((noinline)) float a2_dot(const float *restrict w, const float *restrict x, int n)
{
#ifdef __arm__
    register float r __asm__("s0");
    __asm__ volatile("vldmia %[w]!, {s4-s15}\n vldmia %[x]!, {s16-s27}\n vmul.f32 s0, s4, s16\n vmul.f32 s1, s5, s17\n vmul.f32 s2, s6, s18\n vmul.f32 s3, s7, s19\n b 2f\n"
        "1: vldmia %[w]!, {s4-s15}\n vldmia %[x]!, {s16-s27}\n vfma.f32 s0, s4, s16\n vfma.f32 s1, s5, s17\n vfma.f32 s2, s6, s18\n vfma.f32 s3, s7, s19\n"
        "2: subs %[n], %[n], #12\n vfma.f32 s0, s8, s20\n vfma.f32 s1, s9, s21\n vfma.f32 s2, s10, s22\n vfma.f32 s3, s11, s23\n vfma.f32 s0, s12, s24\n vfma.f32 s1, s13, s25\n vfma.f32 s2, s14, s26\n vfma.f32 s3, s15, s27\n bne 1b\n"
        "vadd.f32 s0, s0, s1\n vadd.f32 s2, s2, s3\n vadd.f32 s0, s0, s2\n"
        : [w] "+r"(w), [x] "+r"(x), [n] "+r"(n), "=t"(r) : : "cc", "memory", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16", "s17", "s18", "s19", "s20", "s21", "s22", "s23", "s24", "s25", "s26", "s27");
    return r;
#else
    float s[4];
    for (int i = 0; i < 4; i++)
        s[i] = w[i] * x[i];
    for (int i = 4; i < n; i++)
        s[i & 3] = MA(w[i], x[i], s[i & 3]);
    return s[0] + s[1] + (s[2] + s[3]);
#endif
}
/* two filters of 24 taps over the same samples, the second straight behind the first: a + p (b - a) */
static __attribute__((noinline)) float a2_pair(const float *restrict w, const float *restrict x, float p)
{
#ifdef __arm__
    const float *v = w + RT;
    register float r __asm__("s0") = p;
    int n = RT;
    __asm__ volatile("vmov.f32 s1, s0\n vmov.f32 s2, #0.5\n vsub.f32 s0, s2, s2\n vmov.f32 s2, s0\n vmov.f32 s3, s0\n vmov.f32 s4, s0\n vmov.f32 s5, s0\n vmov.f32 s6, s0\n vmov.f32 s7, s0\n vmov r3, s1\n vmov.f32 s1, s0\n"
        "1: vldmia %[w]!, {s8-s15}\n vldmia %[v]!, {s16-s23}\n vldmia %[x]!, {s24-s31}\n subs %[n], %[n], #8\n"
        "vfma.f32 s0, s8, s24\n vfma.f32 s1, s9, s25\n vfma.f32 s2, s10, s26\n vfma.f32 s3, s11, s27\n vfma.f32 s4, s16, s24\n vfma.f32 s5, s17, s25\n vfma.f32 s6, s18, s26\n vfma.f32 s7, s19, s27\n"
        "vfma.f32 s0, s12, s28\n vfma.f32 s1, s13, s29\n vfma.f32 s2, s14, s30\n vfma.f32 s3, s15, s31\n vfma.f32 s4, s20, s28\n vfma.f32 s5, s21, s29\n vfma.f32 s6, s22, s30\n vfma.f32 s7, s23, s31\n bne 1b\n"
        "vadd.f32 s0, s0, s1\n vadd.f32 s2, s2, s3\n vadd.f32 s4, s4, s5\n vadd.f32 s6, s6, s7\n vmov s8, r3\n vadd.f32 s0, s0, s2\n vadd.f32 s4, s4, s6\n vsub.f32 s4, s4, s0\n vfma.f32 s0, s8, s4\n"
        : [w] "+r"(w), [v] "+r"(v), [x] "+r"(x), [n] "+r"(n), "+t"(r) : : "cc", "memory", "r3", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16", "s17", "s18", "s19", "s20", "s21", "s22", "s23", "s24", "s25", "s26", "s27", "s28", "s29", "s30", "s31");
    return r;
#else
    float s[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    for (int i = 0; i < RT; i++)
        s[i & 3] = __builtin_fmaf(w[i], x[i], s[i & 3]), s[4 + (i & 3)] = __builtin_fmaf(w[RT + i], x[i], s[4 + (i & 3)]);
    float a = s[0] + s[1] + (s[2] + s[3]), b = s[4] + s[5] + (s[6] + s[7]);
    return __builtin_fmaf(p, b - a, a);
#endif
}
/* the sound between two samples: x is the oldest of RT, t = 0..1 of the way from x[RT/2 - 1] to the next */
INL float a2_between(const float *x, float t)
{
    float p = t * (float)RP;
    int i = (int)p;
    return a2_pair(A2.fir + RT * i, x, p - (float)i);
}

/* the rings hold what silence leaves in them: no settling, no thump */
static __attribute__((noinline)) void a2_quiet(void)
{
    static const float none_[2] = { 0.0f, 0.0f };                   /* and room for two samples: a2_taps works in pairs */
    float u[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, h[3] = { 0.0f, 0.0f, 0.0f };
    for (int l = 0; l < A2L; l++) {
        const layer_t *q = &A2.l[l];
        for (int i = 0; i < q->len + A2B; i++) {
            q->u[3 * i] = u[0], q->u[3 * i + 1] = u[1], q->u[3 * i + 2] = u[2];
            __asm__ volatile("" : : "r"(q) : "memory");
        }
        A2.at[l] = 0;
        float z[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, s[3] = { h[0], h[1], h[2] }, v[3];
        a2_first(q->w + 18, none_, z, 1);
        for (int t = 0; t < (a2k[l] + 1) / 2; t++)
            a2_taps(q->w + (t ? 6 : 0) + 18 * t, u, u, z, 1);
        a2_next(q->l, z, s, u, v, 1);
        for (int c = 0; c < 3; c++)
            h[c] = s[c], u[c] = v[c];
    }
    for (int i = 0; i < 15 + A2B; i++)
        for (int c = 0; c < 3; c++)
            A2.sum[3 * i + c] = h[c];
    zero(A2.up, RT + N);
    float y[1];
    y[0] = (a2_dot(A2.head, A2.sum, 48) + A2.hb) * A2.scale;
    for (int i = 0; i < RT + 3 + A2B; i++)
        A2.dn[i] = y[0];
    A2.tu = 0, A2.td = 147;
}
static __attribute__((noinline)) void a2_start(void)                /* once, when the module is loaded */
{
    for (int i = 0; i <= RP; i++) {                                 /* a windowed sine, cut at .44 of the rate; each place adds up to one */
        float *f = A2.fir + RT * i, s = 0.0f;
        for (int j = 0; j < RT; j++) {
            float x = (float)(j - RT / 2 + 1) - (float)i * (1.0f / RP), a, c, v = x * (1.0f / (RT / 2));
            int neg = x < 0.0f;
            float ax = neg ? -x : x, turn = 0.44f * ax;
            turn -= (float)(int)turn;                               /* sin(2 pi .44 x) */
            float half = turn >= 0.5f ? 1.0f : 0.0f;
            dsp_sincos(2.0f * DSP_PI * (turn - 0.5f * half), &a, &c);
            a = half > 0.0f ? -a : a;
            float h = ax < 1e-4f ? 0.88f : a / (DSP_PI * ax), r = 1.0f - v * v;
            r = r > 0.0f ? fsqrt(r) : 0.0f;
            float e = 6.0f * r * 0.5f, b = 1.0f, m = 1.0f;          /* Kaiser, 6 */
            for (int n = 1; n < 16; n++)
                m *= e / (float)n, b = MA(m, m, b);
            f[j] = h * b, s += f[j];
        }
        for (int j = 0; j < RT; j++)
            f[j] *= 1.0f / s;
    }
}
static __attribute__((noinline)) void a2_bind(const a2_t *q)
{
    const float *w = q->w;
    float *p = A2.w, *u = A2.ring, *fast = a2_quick(), *const end = fast + A2QUICK, off[3] = { 0.0f, 0.0f, 0.0f };
    A2.z = fast, A2.sum = fast + A2Z, fast += A2Z + A2SUM;          /* two numbers a cycle there */
    w += 3;                                                         /* the input's way into three channels: a2_run */
    for (int l = 0; l < A2L; l++) {
        const int k = a2k[l], pad = k & 1;                          /* an odd number of taps gets one of weight zero in front */
        layer_t *y = &A2.l[l];
        y->w = p, y->len = (k - 1) * a2d[l] + A2B;
        const int size = 3 * (y->len + A2B);
        if (a2d[l] <= 7 && end - fast >= size)
            y->u = fast, fast += size;
        else
            y->u = u, u += size;
        const float *bm = w + 9 * k, *L = bm + 6;
        for (int t = 0; t < k + pad; t++) {
            for (int i = 0; i < 3; i++)
                for (int c = 0; c < 3; c++)
                    *p++ = t < pad ? 0.0f : w[(3 * c + i) * k + t - pad];
            if (t == 1) {
                for (int c = 0; c < 3; c++) {                       /* b with the constants of the layers before */
                    float b = bm[c];
                    for (int i = 0; i < 3 * k; i++)
                        b = MA(w[3 * k * c + i], off[i / k], b);
                    *p++ = b;
                }
                for (int c = 0; c < 3; c++)
                    *p++ = bm[3 + c];
            }
        }
        for (int i = 0; i < 3; i++)
            for (int c = 0; c < 3; c++)
                y->l[3 * i + c] = L[3 * c + i];
        y->l[9] = 0.01f;
        for (int c = 0; c < 3; c++)
            off[c] += L[9 + c];
        w = L + 12;
    }
    for (int i = 0; i < 16; i++)
        for (int c = 0; c < 3; c++)
            A2.head[3 * i + c] = w[16 * c + i];
    A2.hb = w[48], A2.scale = w[49];
    a2_quiet();
}
/* 64 samples at 44.1 kHz in x -> y */
static void a2_run(const a2_t *q, const float *restrict x, float *restrict y)
{
    float in[A2B + 1];
    int n = 0;
    for (int i = 0; i < N; i++)
        A2.up[RT + i] = x[i];
    for (; A2.tu < N * 160 && n < A2B; A2.tu += 147)
        in[n++] = a2_between(A2.up + A2.tu / 160 + 1, (float)(A2.tu % 160) * (1.0f / 160.0f));
    A2.tu -= N * 160;
    for (int i = 0; i < RT; i++) {
        A2.up[i] = A2.up[i + N];
        __asm__ volatile("" : : "r"(&A2.up[i]) : "memory");
    }
    float *s = A2.sum + 45;
    zero(s, 3 * (uint32_t)n);
    {   float *u = A2.l[0].u + 3 * A2.at[0];
        for (int i = 0; i < n; i++)
            u[3 * i] = q->w[0] * in[i], u[3 * i + 1] = q->w[1] * in[i], u[3 * i + 2] = q->w[2] * in[i]; }
    for (int l = 0; l < A2L; l++) {
        const layer_t *g = &A2.l[l];
        const int len = g->len, at = A2.at[l], d = a2d[l], k = a2k[l] + (a2k[l] & 1);
        float *u = g->u;
        for (int i = at; i < at + n && i < A2B; i++)                /* the ring's beginning, once more behind its end */
            u[3 * (i + len)] = u[3 * i], u[3 * (i + len) + 1] = u[3 * i + 1], u[3 * (i + len) + 2] = u[3 * i + 2];
        for (int i = at > len ? at : len; i < at + n; i++)          /* what ran over the end, at the beginning */
            u[3 * (i - len)] = u[3 * i], u[3 * (i - len) + 1] = u[3 * i + 1], u[3 * (i - len) + 2] = u[3 * i + 2];
        const float *w = g->w;
        for (int t = 0; t < k; t += 2, w += 18) {
            int a = at - (t < (k - a2k[l]) ? 0 : (k - 1 - t) * d), b = at - (k - 2 - t) * d;
            a += a < 0 ? len : 0, b += b < 0 ? len : 0;
            if (!t)
                a2_first(w + 18, in, A2.z, n);
            a2_taps(w, u + 3 * a, u + 3 * b, A2.z, n);
            w += t ? 0 : 6;
        }
        a2_next(g->l, A2.z, s, u + 3 * at, l < A2L - 1 ? A2.l[l + 1].u + 3 * A2.at[l + 1] : A2.rest, n);
        A2.at[l] = at + n >= len ? at + n - len : at + n;
    }
    float *o = A2.dn + RT + 3;
    for (int i = 0; i < n; i++)
        o[i] = (a2_dot(A2.head, A2.sum + 3 * i, 48) + A2.hb) * A2.scale;
    for (int i = 0; i < 45; i++) {
        A2.sum[i] = A2.sum[i + 3 * n];
        __asm__ volatile("" : : "r"(&A2.sum[i]) : "memory");
    }
    /* back: td is where the next sample stands, in 1/147 of one at 48 kHz; td + tu stays 147 */
    for (int i = 0; i < N; i++, A2.td += 160)
        y[i] = a2_between(A2.dn + A2.td / 147 + 1, (float)(A2.td % 147) * (1.0f / 147.0f));
    A2.td -= 147 * n;
    for (int i = 0; i < RT + 3; i++) {
        A2.dn[i] = A2.dn[i + n];
        __asm__ volatile("" : : "r"(&A2.dn[i]) : "memory");
    }
}
