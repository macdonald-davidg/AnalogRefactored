/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Amp Drive: written by firmware/circuits/kit.py from specs/amp_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 6
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_PD, M_PT, M_PV, M_NU, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Type 1 */ 10.0f, 470.0f, 18.0f, 2.2f, 10.0f, 10.0f, 150.0f, 39.0f, 33.0f, 22.0f, 1.0f, 0.022f, 0.00022f, 0.068f, 0.001f, 0.00022f, 0.1f, 1.0f, 0.047f, 1000.0f, 10.0f, 100.0f, 8.0f, 8.0f },
    { /* Type 2 */ 10.0f, 470.0f, 18.0f, 2.2f, 10.0f, 10.0f, 150.0f, 39.0f, 33.0f, 22.0f, 1.0f, 0.022f, 0.00022f, 0.068f, 0.011f, 0.00022f, 0.1f, 1.0f, 0.047f, 1000.0f, 10.0f, 100.0f, 8.0f, 8.0f },
    { /* Type 3 */ 10.0f, 470.0f, 18.0f, 2.2f, 10.0f, 10.0f, 150.0f, 39.0f, 33.0f, 22.0f, 1.0f, 0.022f, 0.00022f, 0.068f, 0.001f, 0.00022f, 0.1f, 1.0f, 0.047f, 1000.0f, 10.0f, 100.0f, 7.0f, 8.0f },
    { /* Type 4 */ 10.0f, 470.0f, 18.0f, 2.2f, 10.0f, 10.0f, 150.0f, 39.0f, 33.0f, 22.0f, 1.0f, 0.022f, 0.00033f, 0.101f, 0.001f, 0.00033f, 0.1f, 1.0f, 0.047f, 1000.0f, 10.0f, 500.0f, 8.0f, 8.0f },
    { /* Type 5 */ 10.0f, 470.0f, 18.0f, 2.2f, 10.0f, 10.0f, 150.0f, 39.0f, 33.0f, 22.0f, 1.0f, 0.022f, 0.00022f, 0.101f, 0.001f, 0.00022f, 0.1f, 1.0f, 0.094f, 500.0f, 25.0f, 100.0f, 8.0f, 8.0f },
    { /* Type 6 Ge */ 10.0f, 470.0f, 18.0f, 2.2f, 10.0f, 10.0f, 150.0f, 39.0f, 33.0f, 22.0f, 1.0f, 0.022f, 0.00022f, 0.068f, 0.001f, 0.00022f, 0.1f, 1.0f, 0.0235f, 1000.0f, 10.0f, 100.0f, 7.0f, 7.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f }, { 1.2e-10f, 1.05f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_VOL, P_DRIVE, P_TONE, P_VERSION, P_LP, P_K_NU, P_K_ND, P_K_C1, P_K_R4, P_K_C3, P_K_C4, P_K_C6, P_K_C8, P_SUPPLY };
#define NET_N 10
#define NET_M 4
#define NET_P 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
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
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_R4], 0.5f, 47.0f, 1.0f, &r[M_R4]);
    popt(p[P_K_C3], 1.0f, 1000.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C4], 0.1f, 100.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C6], 1.0f, 1000.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C8], 1.0f, 470.0f, 0.001f, &r[M_C8]);
    popt(p[P_SUPPLY], 6.0f, 18.0f, 1.0f, &va);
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
    const float v_VB = va / 2.0f;

    /* 1: first stage | nodes 1 IN 2 a 3 p 4 m 5 o 6 MID 7 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R1]);
    net_rail(3, v_VB, r[M_R2]);
    net_rail(6, va / 2.0f, 1e-6f);
    net_opsat(3, 4, 5, 6, ((va / 2.0f) - 1.5f));
    net_cap(4, 5, r[M_C2]);
    net_res(4, 5, pot((r[M_R3] + (r[M_PD] * k_alog(p[P_DRIVE])))));
    net_res(4, 7, r[M_R4]);
    net_cap(7, 0, r[M_C3]);
    net_finish(&S.s[0], 1, 5, 1.0f, full, 0);

    /* 2: clippers | nodes 1 IN 2 x 3 VB */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 3);
    net_in(1, 1.0f, v_VB);
    net_rail(3, v_VB, 1e-6f);
    net_res(1, 2, r[M_R5]);
    net_cap(2, 3, r[M_C4]);
    net_dio(CJ, 2, 3, d_NU[0], d_NU[1]);
    net_dio(CJ, 3, 2, d_ND[0], d_ND[1]);
    net_finish(&S.s[1], 2, 2, 1.0f, full, 0);

    /* 3: second stage, tone, volume | nodes 1 IN 2 m 3 o 4 MID 5 k 6 a 7 y 8 t 9 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, v_VB);
    net_rail(4, va / 2.0f, 1e-6f);
    net_opsat(1, 2, 3, 4, ((va / 2.0f) - 1.5f));
    net_cap(2, 3, r[M_C5]);
    net_res(2, 3, r[M_R7]);
    net_cap(2, 5, r[M_C6]);
    net_res(5, 0, r[M_R8]);
    net_cap(3, 6, r[M_C7]);
    net_res(6, 7, pot(k_par(r[M_R9], k_ifgt(p[P_LP], 0.5f, 1000000.0f, r[M_R10]))));
    net_cap(7, 8, r[M_C8]);
    net_res(8, 0, pot(((r[M_PT] * k_lin(p[P_TONE])) + r[M_R11])));
    net_res(7, 9, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(9, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_finish(&S.s[2], 1, 9, 0.3f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton0, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 0, 1, 1 },
                         (const uint32_t[]){ 1, 7, 5 }, 1u, 7u, 7u, 1u, 1, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 1, 2, newton1, (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1 }, 3u, 1u, 1u, 3u, 1, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 1, newton0, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1, 1, 1 },
                         (const uint32_t[]){ 3, 2, 15, 15 }, 1u, 15u, 15u, 1u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}
