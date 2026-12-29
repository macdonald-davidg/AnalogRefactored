/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The frame around a pedal model for the GP-200: knobs, oversampling, output limits, recovery (users: range.c and later modules).
 * The module defines OS_LOG2, NK (knobs), and before including this file:
 *   static void design(const float *p, int full);     knobs -> circuit; full: forget all states
 *   static void run(float *x, int n);                 a knob move never calls ctl, so proc compares the live knobs every block. */
#define NMAX 64
#define OS (1 << OS_LOG2)

static struct {
    float p[NK], up[OS_LOG2 + !OS_LOG2][2 * HB_N + 2], dn[OS_LOG2 + !OS_LOG2][2 * HB_N + 2], x[NMAX * OS];
} F;

#ifdef NET_CUR
static __attribute__((noinline, unused, optimize("Os"))) void popt(
#else
INL void popt(
#endif
    float v, float lo, float hi, float scale, float *out)  /* a mod knob; 0 keeps the part */
{
    if (v > 0.0f)
        *out = clampf(v, lo, hi) * scale;
}

INL int pick(float v, int n) { return (int)(clampf(v, 0.0f, (float)(n - 1)) + 0.5f); }
INL float pot(float r) { return r > PW ? r : PW; }                  /* PW: what is left of a pot at its end */

static void clear(void)
{
    for (int l = 0; l < OS_LOG2; l++)
        for (int i = 0; i < 2 * HB_N + 2; i++)
            F.up[l][i] = F.dn[l][i] = 0.0f;
}

static void restart(const float *params)
{
    for (int i = 0; i < NK; i++)
        F.p[i] = params[i];
    clear();
    design(params, 1);
}

#ifdef PEDAL_RATES
/* from 2^a to 2^b times the base rate; a, b constants. Each level goes up once and down once in a block */
INL void rate(float *x, int m, const int a, const int b)
{
#if OS_LOG2 > 0
#pragma GCC unroll 4
    for (int l = a; l < b; l++)
        up2(F.up[l], l ? hb_coef2 : hb_coef, l ? HB_N2 : HB_N, x, m << l);
#pragma GCC unroll 4
    for (int l = a - 1; l >= b; l--)
        down2(F.dn[l], l ? hb_coef2 : hb_coef, l ? HB_N2 : HB_N, x, m << l);
#else
    (void)x, (void)m, (void)a, (void)b;
#endif
}
#endif

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    restart(params);
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0) {
#ifdef PEDAL_WAKE                                                   /* a pedal that does something when it is switched on (its STATE has: static int asleep) */
        asleep = 1;
#endif
        return;
    }
    int part = 0;
    for (int i = 0; i < NK; i++) {
        part |= dsp_bits(params[i]) != dsp_bits(F.p[i]);
        F.p[i] = params[i];
    }
    if (part)
        design(params, 0);
    float *x = F.x;
    int m = n > NMAX ? NMAX : n;
    for (int i = 0; i < m; i++)
        x[i] = clampf(buf[2 * i], -8.0f, 8.0f);
#ifdef PEDAL_RATES                                                  /* the stages have rates of their own: run() changes between them, n at the base rate */
    run(x, m);
#else
#if OS_LOG2 > 0
    up2(F.up[0], hb_coef, HB_N, x, m);
#endif
    for (int l = 1; l < OS_LOG2; l++)
        up2(F.up[l], hb_coef2, HB_N2, x, m << l);
    run(x, m << OS_LOG2);
    for (int l = OS_LOG2 - 1; l > 0; l--)
        down2(F.dn[l], hb_coef2, HB_N2, x, m << l);
#if OS_LOG2 > 0
    down2(F.dn[0], hb_coef, HB_N, x, m);
#endif
#endif
#ifdef PEDAL_LOW                                                    /* stages without much curvature, at the base rate */
    run_low(x, m);
#endif
    int bad = 0;
    for (int i = 0; i < m; i++) {
        float o = x[i];
        bad |= !(o < 1e4f && o > -1e4f);
        o = clampf(o, -8.0f, 8.0f);              /* safety: 18 dB over full scale */
        buf[2 * i] = o;
        buf[2 * i + 1] = o;
    }
    if (bad) {
        restart(params);
        for (uint32_t i = 0; i < 2u * n; i++)
            buf[i] = 0.0f;
    }
}
