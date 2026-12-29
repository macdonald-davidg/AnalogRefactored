/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Follow Dist: written by firmware/circuits/kit.py from specs/follow_dist.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_C1, M_C3, M_C4, M_C5, M_C6, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_PG, M_PD, M_PT, M_PL, M_ND, M_RL, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 100.0f, 2200.0f, 2200.0f, 43.0f, 0.24f, 0.047f, 0.56f, 1.1f, 1.5f, 1000.0f, 11.0f, 100.0f, 51.0f, 820.0f, 4.7f, 47.0f, 4.7f, 0.047f, 0.1f, 1.0f, 0.022f, 0.001f, 0.0001f, 4.7f, 2.2f, 4.7f, 0.0033f, 0.1f, 0.1f, 10.0f, 0.1f, 1000.0f, 1.0f, 100.0f, 1000.0f, 1.0f, 0.15f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_VOL, P_GAIN, P_DRIVE, P_TONE, P_REACT, P_MODE, P_BASS, P_K_ND, P_K_RL, P_K_C15, P_K_C4, P_K_C6, P_K_C11, P_SUPPLY };
#define NET_N 10
#define NET_M 6
#define NET_P 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CJ }
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CV, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton3
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[5]; int ver; } S;
static struct { float led, k, max, rs, rl; } Y;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 1, OS_LOG2 };
static void design(const float *p, int full);
static void run(float *x, int n);
#include "../../effects/sdk/pedal.h"

#pragma GCC push_options
#pragma GCC optimize("Os")
static void design(const float *p, int full)
{
    float r[M_N], va = 9.0f;
    int ver = 0;
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_RL], 30.0f, 1000.0f, 0.001f, &r[M_RL]);
    popt(p[P_K_C15], 5.0f, 2000.0f, 0.001f, &r[M_C15]);
    popt(p[P_K_C4], 1.0f, 470.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C6], 10.0f, 2000.0f, 1e-06f, &r[M_C6]);
    popt(p[P_K_C11], 0.5f, 47.0f, 0.001f, &r[M_C11]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;
    const float l_il = (k_max(((va / 2.0f) - 1.25f), 0.01f) / (r[M_R17] + r[M_R18]));
    const float l_gr = (k_powb((l_il / 16.0f), 0.9f) / r[M_RL]);

    /* 1: Gain | nodes 1 IN 2 a 3 m 4 o 5 VB */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_rail(5, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R1]);
    net_res(3, 4, pot((r[M_PG] * k_lin(p[P_GAIN]))));
    net_opsat(5, 3, 4, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 0, 4, 1.0f, full, 0);

    /* 2: envelope detector | nodes 1 IN 2 e */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 2);
    net_in(1, 1.0f, v_VB);
    net_dio(CJ, 1, 2, 2.52e-06f, 1.752f);
    net_cap(2, 0, r[M_C15]);
    net_rail(2, v_VB, r[M_R12]);
    net_finish(&S.s[1], 1, 2, 1.0f, full, 0);

    /* 3: distorting op-amp, photocoupler across its feedback | nodes 1 IN 2 n 3 q 4 p 5 m 6 o 7 VB 8 za 9 zb */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, v_VB);
    net_rail(7, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C3]);
    net_res(2, 0, r[M_R2]);
    net_cap(2, 3, r[M_C4]);
    net_res(3, 7, r[M_R3]);
    net_res(3, 4, r[M_R4]);
    net_cap(4, 0, r[M_C5]);
    net_cap(5, 6, r[M_C6]);
    net_res(5, 8, r[M_R6]);
    net_cap(8, 0, r[M_C9]);
    net_res(5, 9, r[M_R7]);
    net_cap(9, 0, r[M_C8]);
    net_res(5, 6, pot(k_ifgt(p[P_MODE], 0.5f, 10000000.0f, (r[M_R5] + (r[M_PD] * k_lin(p[P_DRIVE]))))));
    net_var(5, 6, l_gr);
    net_opsat(4, 5, 6, 7, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[2], 1, 6, 1.0f, full, 0);

    /* 4: diodes, Tone | nodes 1 IN 2 a 3 d 4 t 5 c 6 x */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R8]);
    net_cap(2, 3, r[M_C10]);
    net_dio(CA, 3, 0, d_ND[0], d_ND[1]);
    net_res(3, 4, pot((r[M_PT] * k_alog((100.0f - p[P_TONE])))));
    net_res(4, 5, r[M_R9]);
    net_cap(5, 0, r[M_C11]);
    net_cap(5, 6, r[M_C12]);
    net_rail(6, v_VB, r[M_R10]);
    net_finish(&S.s[3], 1, 6, 1.0f, full, 0);

    /* 5: Level | nodes 1 IN 2 m 3 o 4 VB 5 v */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_res(1, 2, r[M_R10]);
    net_res(2, 3, pot((r[M_PL] * k_lin(p[P_VOL]))));
    net_cap(3, 5, (r[M_C13] + k_ifgt(p[P_BASS], 0.5f, r[M_C14], 0.0f)));
    net_res(5, 0, r[M_R11]);
    net_opsat(4, 2, 3, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[4], 0, 5, 0.55f, full, 0);
    Y.rs = 1.0f / (r[M_R17] + r[M_R18]);
    Y.led = va * 0.5f - 1.25f;                                      /* what the LED's resistors see at rest */
    Y.k = (1.0f + r[M_R14] / r[M_R13]) * p[P_REACT] * 0.01f;
    Y.max = va * 0.5f - 0.6f;                                       /* as high as the driver gets */
    Y.rl = 1.0f / r[M_RL];
    (void)l_il;
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 1, 1, newton0, (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 1u, 1, 1)
#define STEP1(in) net_fstep(&S.s[1], (in), 1, 1, newton1, (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, 1u, 0u, 1u, 1u, 0, 0)
#define STEP2(in) net_fstep(&S.s[2], (in), 6, 2, newton2, (const uint32_t[]){ 63, 63 }, \
                         (const uint32_t[]){ 0, 0, 0, 3, 2, 2 }, \
                         (const uint32_t[]){ 1, 2, 4, 63, 23, 39 }, 3u, 63u, 63u, 3u, 1, 1)
#define STEP3(in) net_fstep(&S.s[3], (in), 3, 1, newton3, (const uint32_t[]){ 7 }, \
                         (const uint32_t[]){ 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 2, 4 }, 1u, 7u, 7u, 1u, 1, 0)
#define STEP4(in) net_fstep(&S.s[4], (in), 1, 1, newton0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 1u, 1, 1)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float o = STEP0(x[i]), e = clampf(Y.k * STEP1(o), 0.0f, Y.max);
        float a = cmax((Y.led - e) * Y.rs, 1e-4f);                  /* LED current, mA */
        S.s[2].j.la[1] = fexp2(0.9f * clog2(a * 0.0625f)) * Y.rl;
        o = STEP2(o);
        o = STEP3(o);
        x[i] = STEP4(o);
    }
}
