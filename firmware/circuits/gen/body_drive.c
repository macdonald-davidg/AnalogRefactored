/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Body Drive: written by firmware/circuits/kit.py from specs/body_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R9, M_R10, M_R11, M_R12, M_R13, M_R15, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_PD, M_PA, M_PB, M_PV, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 5.6f, 1000.0f, 10.0f, 5.6f, 27.0f, 5.6f, 1.0f, 2.0f, 2.0f, 27.0f, 2.0f, 0.47f, 5.6f, 0.047f, 1.0f, 0.0001f, 1.0f, 0.22f, 0.1f, 0.047f, 1.0f, 500.0f, 20.0f, 20.0f, 50.0f, 8.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f }, { 1.4e-18f, 2.0f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_VOL, P_TONE, P_DRIVE, P_K_ND, P_K_C1, P_K_R9, P_K_C5, P_K_C4, P_K_C3, P_K_C6, P_K_C7, P_SUPPLY };
#define NET_N 14
#define NET_M 5
#define NET_P 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_OPSOFF
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 5, OS_LOG2 };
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
    popt(p[P_K_R9], 0.2f, 47.0f, 1.0f, &r[M_R9]);
    popt(p[P_K_C5], 5.0f, 2200.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C4], 0.01f, 10.0f, 1.0f, &r[M_C4]);
    popt(p[P_K_C3], 10.0f, 2000.0f, 1e-06f, &r[M_C3]);
    popt(p[P_K_C6], 5.0f, 470.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C7], 1.0f, 470.0f, 0.001f, &r[M_C7]);
    popt(p[P_SUPPLY], 6.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: buffer, clipping stage | nodes 1 IN 2 a 3 b 4 e 5 f 6 p 7 m 8 o 9 MID 10 g 11 h 12 t */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 12);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_rail(3, v_VB, r[M_R2]);
    net_opamp(3, 4, 4);
    net_cap(4, 5, r[M_C2]);
    net_res(5, 6, r[M_R4]);
    net_rail(6, v_VB, r[M_R5]);
    net_res(7, 10, r[M_R9]);
    net_cap(10, 0, r[M_C5]);
    net_res(7, 11, r[M_R7]);
    net_cap(11, 12, r[M_C4]);
    net_res(12, 0, pot((r[M_PA] * k_alog(p[P_TONE]))));
    net_cap(7, 8, r[M_C3]);
    net_dio(CA, 7, 8, d_ND[0], d_ND[1]);
    net_res(7, 8, pot((r[M_R6] + (r[M_PD] * k_alog(p[P_DRIVE])))));
    net_rail(9, va / 2.0f, 1e-6f);
    net_opsat(6, 7, 8, 9, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[0], 1, 8, 1.0f, full, 0);

    /* 2: second stage, volume | nodes 1 IN 2 p 3 m 4 o 5 MID 6 k 7 t 8 a 9 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R10]);
    net_cap(2, 0, r[M_C6]);
    net_rail(2, v_VB, r[M_R11]);
    net_res(3, 4, r[M_R12]);
    net_res(3, 6, r[M_R13]);
    net_cap(6, 7, r[M_C7]);
    net_res(7, 0, pot(k_par(((r[M_PB] * k_alog(p[P_TONE])) + 0.001f), ((r[M_PB] * (1.0f - k_alog(p[P_TONE]))) + 0.001f))));
    net_cap(4, 8, r[M_C8]);
    net_res(8, 9, pot((r[M_R15] + (r[M_PV] * (1.0f - k_lin(p[P_VOL]))))));
    net_res(9, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_rail(5, va / 2.0f, 1e-6f);
    net_opsat(2, 3, 4, 5, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[1], 0, 9, 0.28f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 2, newton0, (const uint32_t[]){ 31, 31 },
                         (const uint32_t[]){ 0, 0, 2, 2, 3 },
                         (const uint32_t[]){ 1, 3, 7, 11, 31 }, 3u, 31u, 31u, 3u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton1, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 0, 1, 1 },
                         (const uint32_t[]){ 1, 3, 7 }, 1u, 7u, 7u, 1u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
