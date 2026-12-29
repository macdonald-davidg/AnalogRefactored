/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Light Drive: written by firmware/circuits/kit.py from specs/light_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_PD, M_PT, M_PV, M_NU, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 430.0f, 5.6f, 3.3f, 12.0f, 5.6f, 4.7f, 3.9f, 3.3f, 4.7f, 5.6f, 0.047f, 0.0001f, 0.47f, 0.047f, 0.01f, 1.0f, 0.22f, 500.0f, 10.0f, 100.0f, 8.0f, 6.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f }, { 2.52e-06f, 5.256f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_VOL, P_DRIVE, P_TONE, P_K_NU, P_K_ND, P_K_C1, P_K_R3, P_K_C4, P_K_C3, P_K_C2, P_K_C5, P_K_C7, P_SUPPLY };
#define NET_N 10
#define NET_M 4
#define NET_P 3
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define NET_OPSOFF
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CJ, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 4, OS_LOG2 };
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
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_R3], 0.5f, 47.0f, 1.0f, &r[M_R3]);
    popt(p[P_K_C4], 1.0f, 470.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C3], 10.0f, 2200.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C2], 10.0f, 2000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_C5], 1.0f, 100.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C7], 5.0f, 1000.0f, 0.001f, &r[M_C7]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    int n_NU = pick(p[P_K_NU], 8);
    const float *d_NU = dio[(n_NU ? n_NU : (int)r[M_NU]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = ((va * r[M_R10]) / (r[M_R9] + r[M_R10]));

    /* 1: clipping stage | nodes 1 IN 2 p 3 m 4 o 5 MID 6 n 7 h */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_rail(2, v_VB, r[M_R1]);
    net_cap(3, 4, r[M_C2]);
    net_dio(CJ, 3, 4, d_NU[0], d_NU[1]);
    net_dio(CJ, 4, 3, d_ND[0], d_ND[1]);
    net_res(3, 4, pot((r[M_R2] + (r[M_PD] * k_alog(p[P_DRIVE])))));
    net_res(3, 6, r[M_R3]);
    net_cap(6, 0, r[M_C4]);
    net_res(6, 7, r[M_R4]);
    net_cap(7, 0, r[M_C3]);
    net_rail(5, va / 2.0f, 1e-6f);
    net_opsat(2, 3, 4, 5, ((va / 2.0f) - 1.0f));
    net_finish(&S.s[0], 2, 4, 1.0f, full, 0);

    /* 2: second stage, tone, volume | nodes 1 IN 2 p 3 m 4 o 5 MID 6 a 7 t 8 s 9 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R5]);
    net_cap(2, 0, r[M_C5]);
    net_res(3, 4, r[M_R6]);
    net_rail(3, v_VB, r[M_R7]);
    net_cap(4, 6, r[M_C6]);
    net_res(6, 7, r[M_R8]);
    net_res(7, 8, pot((r[M_PT] * k_alog(p[P_TONE]))));
    net_cap(8, 0, r[M_C7]);
    net_res(7, 9, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(9, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_rail(5, va / 2.0f, 1e-6f);
    net_opsat(2, 3, 4, 5, ((va / 2.0f) - 1.0f));
    net_finish(&S.s[1], 0, 9, 2.8f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 3, newton0, (const uint32_t[]){ 15, 15, 15 },
                         (const uint32_t[]){ 0, 7, 4, 4 },
                         (const uint32_t[]){ 1, 15, 5, 9 }, 7u, 15u, 15u, 7u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton1, (const uint32_t[]){ 1 },
                         (const uint32_t[]){ 0, 1, 1 },
                         (const uint32_t[]){ 1, 3, 5 }, 1u, 7u, 7u, 1u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
