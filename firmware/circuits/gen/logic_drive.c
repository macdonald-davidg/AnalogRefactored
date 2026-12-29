/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Logic Drive: written by firmware/circuits/kit.py from specs/logic_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_C1, M_C2, M_C3, M_C4, M_C5, M_PD, M_PV, M_BN, M_BP, M_VT, M_RO, M_N };
static const float parts[N_VER][M_N] = {
    { /* Drive */ 100.0f, 10000.0f, 2200.0f, 100.0f, 1000.0f, 1.0f, 0.068f, 5.1e-05f, 0.033f, 0.0001f, 10.0f, 1000.0f, 10.0f, 1.9f, 0.31f, 1.5f, 13.0f },
    { /* Fuzz */ 100.0f, 10000.0f, 2200.0f, 100.0f, 1000.0f, 0.1f, 0.1f, 1e-05f, 0.047f, 1e-05f, 10.0f, 1000.0f, 10.0f, 1.9f, 0.31f, 1.5f, 13.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_VOL, P_DRIVE, P_VERSION, P_BOOST, P_K_R1, P_K_C1, P_K_C3, P_K_C2, P_K_C4, P_K_R5, P_K_R6, P_SUPPLY };
#define NET_N 6
#define NET_M 3
#define NET_P 4
#define NET_S 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CF, CF, CF, CF }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 3, OS_LOG2 };
static void design(const float *p, int full);
static void run(float *x, int n);
#include "../../effects/sdk/pedal.h"

#pragma GCC push_options
#pragma GCC optimize("Os")
static void design(const float *p, int full)
{
    float r[M_N], va = 9.0f;
    int ver = pick(p[P_VERSION], N_VER);
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_R1], 1.0f, 470.0f, 1.0f, &r[M_R1]);
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C3], 1.0f, 470.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C2], 5.0f, 1000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_C4], 5.0f, 1000.0f, 1e-06f, &r[M_C4]);
    popt(p[P_K_R5], 50.0f, 5000.0f, 1.0f, &r[M_R5]);
    popt(p[P_K_R6], 0.1f, 10.0f, 1.0f, &r[M_R6]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VS = ((2.0f * r[M_VT]) + ((fsqrt((1.0f + ((8.0f * ((r[M_R6] * r[M_BN]) / ((1.0f + fsqrt((r[M_BN] / r[M_BP]))) * (1.0f + fsqrt((r[M_BN] / r[M_BP])))))) * (va - (2.0f * r[M_VT]))))) - 1.0f) / (4.0f * ((r[M_R6] * r[M_BN]) / ((1.0f + fsqrt((r[M_BN] / r[M_BP]))) * (1.0f + fsqrt((r[M_BN] / r[M_BP]))))))));

    /* 1: first inverter | nodes 1 IN 2 a 3 g 4 o 5 VS 6 h */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_rail(5, v_VS, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_fet(-1, 4, 3, 5, r[M_BP], r[M_VT]);
    net_fet(1, 4, 3, 0, r[M_BN], r[M_VT]);
    net_res(4, 5, r[M_RO]);
    net_res(4, 0, r[M_RO]);
    net_cap(3, 4, r[M_C2]);
    net_res(3, 4, pot((k_par(r[M_R2], k_ifgt(p[P_BOOST], 1.5f, 10000000.0f, k_ifgt(p[P_BOOST], 0.5f, r[M_R3], r[M_R4]))) + (r[M_PD] * k_lin(p[P_DRIVE])))));
    net_cap(4, 6, r[M_C3]);
    net_res(6, 0, 200.0f);
    net_finish(&S.s[0], 4, 4, 1.0f, full, 0);

    /* 2: second inverter, volume | nodes 1 IN 2 g 3 o 4 VS 5 v 6 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VS / 2.0f);
    net_rail(4, v_VS, 1e-6f);
    net_cap(1, 2, r[M_C3]);
    net_fet(-1, 3, 2, 4, r[M_BP], r[M_VT]);
    net_fet(1, 3, 2, 0, r[M_BN], r[M_VT]);
    net_res(3, 4, r[M_RO]);
    net_res(3, 0, r[M_RO]);
    net_cap(2, 3, r[M_C4]);
    net_res(2, 3, r[M_R5]);
    net_short(3, 5, r[M_C5]);
    net_res(5, 6, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(6, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_finish(&S.s[1], 4, 6, 0.65f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 4, newton0, (const uint32_t[]){ 7, 7, 7, 7 },
                         (const uint32_t[]){ 15, 15, 15 },
                         (const uint32_t[]){ 1, 2, 4 }, 15u, 7u, 7u, 15u, 1, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 4, newton0, (const uint32_t[]){ 3, 3, 3, 3 },
                         (const uint32_t[]){ 15, 15 },
                         (const uint32_t[]){ 1, 2 }, 15u, 3u, 3u, 15u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
