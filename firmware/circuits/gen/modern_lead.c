/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Modern Lead: written by firmware/circuits/kit.py from specs/modern_lead.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_PD, M_PT, M_PP, M_PV, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 1.0f, 1.0f, 10.0f, 1000.0f, 0.47f, 0.47f, 0.22f, 100.0f, 0.1f, 0.022f, 3.3e-05f, 0.0001f, 0.22f, 0.1f, 0.0001f, 2.2f, 0.022f, 0.022f, 1.0f, 2.2f, 100.0f, 10.0f, 20.0f, 10.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f }, { 0.0002f, 2.6f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_GAIN, P_TONE, P_VOL, P_PRES, P_VOICE, P_K_C1, P_K_R3, P_K_C4, P_K_C5, P_K_C6, P_K_C8, P_SUPPLY };
#define NET_N 8
#define NET_M 3
#define NET_P 2
#define NET_S 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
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
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[4]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 3, OS_LOG2 };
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
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_R3], 0.2f, 22.0f, 1.0f, &r[M_R3]);
    popt(p[P_K_C4], 1.0f, 1000.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C5], 1.0f, 1000.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C6], 10.0f, 3000.0f, 1e-06f, &r[M_C6]);
    popt(p[P_K_C8], 1.0f, 220.0f, 0.001f, &r[M_C8]);
    popt(p[P_SUPPLY], 6.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;
    const float l_up = k_ifgt(p[P_VOICE], 1.5f, 3.0f, k_ifgt(p[P_VOICE], 0.5f, 6.0f, 8.0f));
    const float *d_up = dio[(int)l_up - 1];
    const float l_dn = k_ifgt(p[P_VOICE], 1.5f, 3.0f, k_ifgt(p[P_VOICE], 0.5f, 3.0f, 8.0f));
    const float *d_dn = dio[(int)l_dn - 1];

    /* 1: first stage | nodes 1 IN 2 a 3 p 4 m 5 o 6 MID 7 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_rail(2, v_VB, r[M_R1]);
    net_res(2, 3, r[M_R2]);
    net_cap(4, 5, r[M_C3]);
    net_res(4, 5, pot((r[M_PD] * k_lin(p[P_GAIN]))));
    net_res(4, 7, r[M_R3]);
    net_cap(7, 0, r[M_C4]);
    net_rail(6, va / 2.0f, 1e-6f);
    net_opsat(3, 4, 5, 6, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[0], 0, 5, 1.0f, full, 0);

    /* 2: second stage | nodes 1 IN 2 a 3 m 4 VB 5 o 6 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_res(1, 2, pot(((r[M_PD] * (1.0f - k_lin(p[P_GAIN]))) + r[M_R4])));
    net_cap(2, 3, r[M_C5]);
    net_rail(6, va / 2.0f, 1e-6f);
    net_opsat(4, 3, 5, 6, ((va / 2.0f) - 1.5f));
    net_res(3, 5, r[M_R5]);
    net_cap(3, 5, r[M_C6]);
    net_finish(&S.s[1], 1, 5, 1.0f, full, 0);

    /* 3: clippers, tone, presence | nodes 1 IN 2 x 3 d 4 q 5 t 6 u 7 s 8 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C7]);
    net_res(2, 3, r[M_R6]);
    net_res(3, 4, pot(k_ifgt(p[P_VOICE], 1.5f, 0.002f, k_ifgt(p[P_VOICE], 0.5f, r[M_R8], r[M_R7]))));
    net_dio(CJ, 0, 4, d_up[0], d_up[1]);
    net_dio(CJ, 4, 0, d_dn[0], d_dn[1]);
    net_res(3, 5, pot((r[M_PT] * k_alog((100.0f - p[P_TONE])))));
    net_cap(5, 0, r[M_C8]);
    net_res(5, 6, pot((r[M_PP] * (1.0f - k_lin(p[P_PRES])))));
    net_res(6, 7, pot((r[M_PP] * k_lin(p[P_PRES]))));
    net_cap(7, 0, r[M_C9]);
    net_short(6, 8, r[M_C10]);
    net_res(8, 0, r[M_R9]);
    net_finish(&S.s[2], 2, 6, 1.0f, full, 0);

    /* 4: buffer, level | nodes 1 IN 2 z 3 f 4 a 5 w */
    net_begin(2.0 * 44.1, 5);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C10]);
    net_res(2, 0, r[M_R9]);
    net_opamp(2, 3, 3);
    net_cap(3, 4, r[M_C11]);
    net_res(4, 5, pot(((r[M_PV] * (1.0f - k_alog(p[P_VOL]))) + (r[M_R10] * 0.0f))));
    net_res(5, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_finish(&S.s[3], 0, 5, 1.1f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton0, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 0, 1, 1 },
                         (const uint32_t[]){ 1, 7, 5 }, 1u, 7u, 7u, 1u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton1, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 2, newton2, (const uint32_t[]){ 7, 7 },
                         (const uint32_t[]){ 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4 }, 3u, 7u, 7u, 3u, 1, 0);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0, 0 },
                         (const uint32_t[]){ 1, 3 }, 0u, 3u, 3u, 0u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}

static void run_low(float *x, int n)
{
    run3(&S.s[3], x, n);
}
