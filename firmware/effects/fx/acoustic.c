/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*all of it is linear. The networks in front of the pots (acoustic.h, written by acoustic.py): body (steep low-pass, three
 * resonances summed), a band-pass for the pick, a steep high-pass for the strings; one set for each place of the Mode switch. The pots with what hangs on them are worked out here, exactly. */
#include "../sdk/fx.h"
#include "acoustic.h"
enum { P_BODY, P_TOP, P_MODE, P_LEVEL, NK };
#define LEN(k) (int)(sizeof(k) / sizeof(k[0]))
#define MAXN 8
static struct { float body[2 * MAXN], band[2 * MAXN], high[2 * MAXN], mix[8], c[3], k[3][2], lv; } ST;       /* k: gain and pole of each branch behind its pot */
_Static_assert(LEN(K_MIX) <= 4 && LEN(K_BODY0) <= MAXN && LEN(K_BODY1) <= MAXN && LEN(K_BODY2) <= MAXN && LEN(K_BODY3) <= MAXN && LEN(K_BAND0) <= MAXN && LEN(K_HIGH0) <= MAXN && LEN(K_HIGH2) <= MAXN, "state");
static struct { int clean, mode; float gate; } S;

static void wipe(void) { zero((float *)(void *)&ST, offsetof(__typeof__(ST), k) / 4); S.clean = 1; }

/* a pot (top part a, lower part b, kOhm) with the foot f, a load l (0: none), then c nF and r kOhm into the summing point: gain as if 10 k led to the summing point and one-pole coefficient of its high-pass */
static void branch(float *q, float a, float b, float f, float l, float c, float r)
{
    float g = 1.0f / (a + 0.01f), h = 1.0f / (b + f + 0.01f) + l, rt = 1.0f / (g + h) + r, s, t;
    dsp_sincos(500.0f * 1000.0f / (6.2831853f * 0.5f * c * rt) * (1.0f / FS) * 2.0f * DSP_PI * 0.5f, &s, &t);
    float w = s / t, n = 1.0f / (1.0f + w);
    q[0] = 10.0f / rt * g / (g + h) * n;
    q[1] = (1.0f - w) * n;
}
static void aim(const float *p, float q[3][2])
{
    float b = clampf(p[P_BODY], 0.0f, 100.0f) * 0.1f, t = clampf(p[P_TOP], 0.0f, 100.0f) * 0.1f;
    branch(q[0], 10.0f - b, b, 0.68f, 0.1f, 1000.0f, 10.0f);
    branch(q[1], t, 10.0f - t, 2.2f, 0.0f, 3.3f, 68.0f);
    branch(q[2], 10.0f - t, t, 1.5f, 0.1f, 1.5f, 15.0f);
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.mode = -1, S.gate = 1.0f;
    wipe();
    aim(params, ST.k);
    ST.lv = k01(params[P_LEVEL]);
}
static __attribute__((noinline)) void chain(const bq_t *k, int m, float *z, float *x)
{
    for (int i = 0; i < m; i++)
        bq_block(k + i, z + 2 * i, x, N);
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key, (void)beat;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            wipe();
        return;
    }
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f)) {
        ctl(params, beat);
        S.clean = 0;
    }
    int want = (int)(clampf(params[P_MODE], 0.0f, 3.0f) + 0.5f), mo;
    if (S.mode < 0)
        S.mode = want;
    if (want != S.mode && S.gate <= 0.0f) {                         /* a switch: the sound goes down in six blocks, the new filters start from silence and come up as fast */
        zero(ST.body, 6 * MAXN);
        S.mode = want;
    }
    mo = S.mode;
    float e = S.gate, to = want != mo ? (e > 1.0f / 6.0f ? e - 1.0f / 6.0f : 0.0f) : (e < 5.0f / 6.0f ? e + 1.0f / 6.0f : 1.0f), de = (to - e) * (1.0f / N);
    S.gate = to;
    static const struct { const bq_t *k; int n; } B[4] = { { K_BODY0, LEN(K_BODY0) }, { K_BODY1, LEN(K_BODY1) }, { K_BODY2, LEN(K_BODY2) }, { K_BODY3, LEN(K_BODY3) } },
                                                  M[4] = { { K_BAND0, LEN(K_BAND0) }, { K_BAND1, LEN(K_BAND1) }, { K_BAND2, LEN(K_BAND2) }, { K_BAND3, LEN(K_BAND3) } };
    static float x[3][N], y[N];
    for (int i = 0; i < N; i++)
        x[0][i] = x[1][i] = x[2][i] = clampf(buf[2 * i], -8.0f, 8.0f);
    chain(B[mo].k, B[mo].n, ST.body, x[0]);
    chain(M[mo].k, M[mo].n, ST.band, x[1]);
    if (mo == 2)
        chain(K_HIGH2, LEN(K_HIGH2), ST.high, x[2]);
    else
        chain(K_HIGH0, LEN(K_HIGH0), ST.high, x[2]);
    float q[3][2];
    aim(params, q);
    for (int i = 0; i < N; i++)
        y[i] = 0.0f;
    for (int j = 0; j < 3; j++) {                                   /* each branch: u - its last value, through the pole; the state holds what is left over */
        float g = ST.k[j][0], a = ST.k[j][1], dg = 0.2f * (q[j][0] - g) * (1.0f / N), da = 0.2f * (q[j][1] - a) * (1.0f / N), z = ST.c[j];
        for (int i = 0; i < N; i++) {
            float u = x[j][i], v = u + z;
            z = MA(a, v, -u);
            y[i] = MA(g, v, y[i]);
            g += dg, a += da;
        }
        ST.k[j][0] = g, ST.k[j][1] = a, ST.c[j] = z;
    }
    chain(K_MIX, LEN(K_MIX), ST.mix, y);
    float l = ST.lv, dl = 0.2f * (k01(params[P_LEVEL]) - l) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        buf[2 * i] = buf[2 * i + 1] = l * e * clampf(y[i], -4.0f, 4.0f);      /* the last op-amp's supply */
        l += dl, e += de;
    }
    ST.lv = l;
}
