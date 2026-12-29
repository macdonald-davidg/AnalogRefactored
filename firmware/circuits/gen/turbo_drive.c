/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Turbo Drive: written by firmware/circuits/kit.py from specs/turbo_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R28, M_R29, M_R30, M_R31, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_PD, M_PT, M_PV, M_JB, M_JV, M_VZ, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 1000.0f, 10.0f, 100.0f, 4.7f, 2.2f, 4.7f, 4.7f, 2.2f, 100.0f, 10.0f, 100.0f, 4.7f, 2.2f, 4.7f, 270.0f, 1.8f, 0.82f, 10.0f, 4.7f, 100.0f, 4.7f, 4.7f, 4.7f, 4.7f, 0.68f, 47.0f, 470.0f, 10.0f, 100.0f, 1.0f, 0.022f, 0.018f, 0.1f, 0.0001f, 0.022f, 0.0068f, 0.01f, 0.15f, 0.0001f, 0.01f, 0.018f, 0.027f, 1.0f, 10.0f, 1.0f, 0.022f, 1.0f, 250.0f, 10.0f, 50.0f, 14.0f, -0.53f, 5.6f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_VOL, P_TONE, P_DRIVE, P_K_C2, P_K_R7, P_K_C3, P_K_C7, P_K_R16, P_K_C8, P_K_C6, P_K_VZ, P_SUPPLY };
#define NET_N 20
#define NET_M 5
#define NET_P 4
#define NET_S 3
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 4
#define CMASK { { 3, 3, 0, 0 }, { 3, 3, 3, 3 }, { 3, 2, 3, 3 }, { 3, 2, 3, 3 } }
#define CTYPE { CF, CF, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 3
#define CMASK { { 3, 0, 0 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 4, OS_LOG2 };
static void design(const float *p, int full);
static void run(float *x, int n);
#define PEDAL_LOW
static void run_low(float *x, int n);
#include "../../effects/sdk/pedal.h"

#pragma GCC push_options
#pragma GCC optimize("Os")
static void design(const float *p, int full)
{
    float r[M_N], va = 9.0f;
    int ver = 0;
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C2], 1.0f, 470.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_R7], 0.5f, 47.0f, 1.0f, &r[M_R7]);
    popt(p[P_K_C3], 1.0f, 1000.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C7], 1.0f, 470.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_R16], 10.0f, 1000.0f, 1.0f, &r[M_R16]);
    popt(p[P_K_C8], 1.0f, 1000.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_C6], 0.5f, 100.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_VZ], 3.5f, 12.0f, 1.0f, &r[M_VZ]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;
    const float v_VC = k_min(r[M_VZ], (va - 0.6f));
    const float v_VD = (k_min(r[M_VZ], (va - 0.6f)) / 2.0f);

    /* 1: first discrete op-amp | nodes 1 IN 2 a 3 b 4 f 5 g 6 d 7 s 8 VC 9 m 10 o 11 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 11);
    net_in(1, 1.0f, 0.0f);
    net_rail(8, v_VC, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 0, r[M_R2]);
    net_opamp(3, 4, 4);
    net_cap(4, 5, r[M_C2]);
    net_rail(5, v_VD, r[M_R4]);
    net_jsat(6, 5, 7, r[M_JB], r[M_JV]);
    net_jsat(8, 9, 7, r[M_JB], r[M_JV]);
    net_res(7, 0, r[M_R5]);
    net_res(8, 6, r[M_R6]);
    net_bjta(-1, 10, 6, 8, 2e-11f, 200.0f);
    net_res(10, 0, r[M_R9]);
    net_cap(9, 10, r[M_C4]);
    net_res(9, 10, pot((r[M_R8] + (r[M_PD] * k_alog(p[P_DRIVE])))));
    net_res(9, 11, r[M_R7]);
    net_cap(11, 0, r[M_C3]);
    net_bjtc(-1, 10, 6, 8, 2e-11f, 5.0f);
    const float g0[] = { -0.34f, -0.34f, 0.6f, (0.6f - (r[M_VZ] / 2.0f)) };
    net_finish(&S.s[0], 3, 10, 1.0f, full, g0);

    /* 2: second discrete op-amp | nodes 1 IN 2 a 3 h 4 g 5 d 6 s 7 VC 8 m 9 o 10 x 11 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 11);
    net_in(1, 1.0f, v_VD);
    net_rail(7, v_VC, 1e-6f);
    net_cap(1, 2, r[M_C5]);
    net_res(2, 0, r[M_R10]);
    net_res(2, 3, r[M_R11]);
    net_cap(3, 0, r[M_C6]);
    net_cap(3, 4, r[M_C7]);
    net_rail(4, v_VD, r[M_R12]);
    net_jsat(5, 4, 6, r[M_JB], r[M_JV]);
    net_jsat(7, 8, 6, r[M_JB], r[M_JV]);
    net_res(6, 0, r[M_R13]);
    net_res(7, 5, r[M_R14]);
    net_bjta(-1, 9, 5, 7, 2e-11f, 200.0f);
    net_res(9, 10, r[M_R17]);
    net_res(10, 0, r[M_R18]);
    net_cap(8, 9, r[M_C9]);
    net_res(8, 9, r[M_R16]);
    net_res(8, 11, r[M_R15]);
    net_cap(11, 0, r[M_C8]);
    net_bjtc(-1, 9, 5, 7, 2e-11f, 5.0f);
    const float g1[] = { -0.34f, -0.34f, 0.6f, (0.6f - (r[M_VZ] / 2.0f)) };
    net_finish(&S.s[1], 3, 10, 1.0f, full, g1);

    /* 3: Tone, recovery stage, Level, buffer | nodes 1 IN 2 y 3 z 4 t 5 w 6 u 7 b 8 c 9 e 10 o 11 e2 12 n 13 v 14 l 15 r 16 b3 17 q 18 j 19 out */
    net_begin(2.0 * 44.1, 19);
    net_in(1, 1.0f, v_VD * 0.313f);
    net_res(1, 2, r[M_R19]);
    net_res(2, 3, r[M_R20]);
    net_cap(3, 0, r[M_C10]);
    net_cap(2, 4, r[M_C11]);
    net_res(4, 5, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(5, 6, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_cap(6, 0, r[M_C12]);
    net_short(5, 7, r[M_C13]);
    net_rail(7, v_VB, r[M_R21]);
    net_bjta(1, 8, 7, 9, 2e-11f, 400.0f);
    net_res(9, 0, r[M_R22]);
    net_rail(8, va, r[M_R23]);
    net_bjta(-1, 10, 8, 11, 2e-11f, 300.0f);
    net_rail(11, va, r[M_R25]);
    net_cap(11, 12, r[M_C14]);
    net_rail(12, va, r[M_R26]);
    net_res(10, 0, r[M_R24]);
    net_short(10, 13, r[M_C15]);
    net_res(13, 14, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(14, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_res(14, 15, r[M_R27]);
    net_cap(15, 16, r[M_C16]);
    net_rail(16, v_VB, r[M_R28]);
    net_opamp(16, 17, 17);
    net_res(17, 0, r[M_R29]);
    net_short(17, 18, r[M_C17]);
    net_res(18, 0, r[M_R30]);
    net_res(18, 19, r[M_R31]);
    net_bjtc(-1, 10, 8, 11, 2e-11f, 5.0f);
    net_finish(&S.s[2], 2, 19, 1.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 4, newton0, (const uint32_t[]){ 3, 12, 0, 12 },
                         (const uint32_t[]){ 0, 0, 12, 12 },
                         (const uint32_t[]){ 1, 3, 4, 8 }, 1u, 3u, 12u, 12u, 0, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 4, newton0, (const uint32_t[]){ 7, 24, 0, 24 },
                         (const uint32_t[]){ 0, 0, 0, 12, 12 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 1u, 7u, 24u, 12u, 0, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 3, newton1, (const uint32_t[]){ 7, 8, 16 },
                         (const uint32_t[]){ 1, 1, 1, 6, 6 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 1u, 7u, 16u, 6u, 0, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}

static void run_low(float *x, int n)
{
    run2(&S.s[2], x, n);
}
