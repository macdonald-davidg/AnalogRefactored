/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Singing Fuzz: written by firmware/circuits/kit.py from specs/singing_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_PD, M_PT, M_PV, M_H, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 15.0f, 220.0f, 470.0f, 470.0f, 15.0f, 1.0f, 10.0f, 10.0f, 10.0f, 2200.0f, 10.0f, 33.0f, 33.0f, 1000.0f, 100.0f, 56.0f, 15.0f, 6.8f, 0.022f, 10.0f, 10.0f, 0.01f, 10.0f, 0.00027f, 0.047f, 0.0022f, 0.001f, 0.047f, 1.0f, 0.047f, 1000.0f, 100.0f, 50.0f, 200.0f, 1.0f },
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
enum { P_DRIVE, P_TONE, P_VOL, P_K_ND, P_K_C1, P_K_C4, P_K_C6, P_K_R11, P_K_C9, P_K_C8, P_K_R12, P_K_R2, P_K_H, P_SUPPLY };
#define NET_N 11
#define NET_M 5
#define NET_P 2
#define NET_S 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 0 }, { 3, 3 } }
#define CTYPE { CA, CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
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
    popt(p[P_K_C1], 0.5f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C4], 0.5f, 220.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C6], 10.0f, 5000.0f, 1e-06f, &r[M_C6]);
    popt(p[P_K_R11], 100.0f, 5000.0f, 1.0f, &r[M_R11]);
    popt(p[P_K_C9], 0.1f, 47.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C8], 0.1f, 47.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_R12], 1.0f, 100.0f, 1.0f, &r[M_R12]);
    popt(p[P_K_R2], 1.0f, 220.0f, 1.0f, &r[M_R2]);
    popt(p[P_K_H], 50.0f, 800.0f, 1.0f, &r[M_H]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: first transistor | nodes 1 IN 2 i 3 b 4 f 5 c 6 k 7 q 8 p */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R2]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 0, r[M_R3]);
    net_res(3, 4, r[M_R4]);
    net_cap(4, 0, r[M_C2]);
    net_res(4, 5, r[M_R5]);
    net_bjta(1, 5, 3, 0, 2e-11f, r[M_H]);
    net_res(5, 6, r[M_R6]);
    net_cap(6, 0, r[M_C3]);
    net_rail(6, va, r[M_R7]);
    net_cap(5, 7, r[M_C4]);
    net_res(7, 8, r[M_R8]);
    net_rail(8, v_VB, r[M_R9]);
    net_bjtc(1, 5, 3, 0, 2e-11f, 5.0f);
    net_finish(&S.s[0], 1, 8, 1.0f, full, 0);

    /* 2: op-amp, diodes, tone | nodes 1 IN 2 m 3 o 4 VB 5 k 6 x 7 d 8 t 9 w 10 u */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_opsat(1, 2, 3, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_res(2, 3, r[M_R11]);
    net_cap(2, 3, r[M_C6]);
    net_res(2, 5, pot((r[M_R10] + (r[M_PD] * k_alog((100.0f - p[P_DRIVE]))))));
    net_cap(5, 4, r[M_C5]);
    net_res(3, 6, r[M_R12]);
    net_cap(6, 7, r[M_C7]);
    net_dio(CA, 7, 0, d_ND[0], d_ND[1]);
    net_cap(7, 8, r[M_C8]);
    net_res(8, 0, r[M_R14]);
    net_res(8, 9, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(9, 10, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_res(7, 10, r[M_R13]);
    net_cap(10, 0, r[M_C9]);
    net_res(9, 0, 620.0f);
    net_finish(&S.s[1], 2, 9, 1.0f, full, 0);

    /* 3: second transistor, Volume | nodes 1 IN 2 b 3 g 4 e 5 c 6 v 7 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, 0.0f);
    net_short(1, 2, r[M_C10]);
    net_res(2, 3, r[M_R15]);
    net_rail(3, va, r[M_R16]);
    net_res(3, 0, r[M_R17]);
    net_short(3, 4, r[M_C11]);
    net_bjta(1, 5, 2, 4, 2e-11f, r[M_H]);
    net_rail(5, va, r[M_R18]);
    net_res(4, 0, r[M_R19]);
    net_cap(5, 6, r[M_C12]);
    net_res(6, 7, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(7, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_finish(&S.s[2], 1, 7, 2.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 2, newton0, (const uint32_t[]){ 15, 15 },
                         (const uint32_t[]){ 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 3u, 15u, 15u, 3u, 0, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 2, newton1, (const uint32_t[]){ 3, 31 },
                         (const uint32_t[]){ 1, 1, 3, 3, 3 },
                         (const uint32_t[]){ 3, 2, 7, 11, 19 }, 3u, 31u, 31u, 3u, 1, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 1, 1, newton2, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 1 },
                         (const uint32_t[]){ 1 }, 1u, 0u, 1u, 1u, 0, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}
