/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Halo Fuzz: written by firmware/circuits/kit.py from specs/halo_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_PT, M_PO, M_PB, M_PV, M_H, M_HD, M_ND, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 1000.0f, 4.7f, 2.2f, 470.0f, 4.7f, 0.22f, 8.2f, 220.0f, 220.0f, 1.0f, 0.47f, 47.0f, 47.0f, 100.0f, 15.0f, 1.0f, 10.0f, 0.01f, 4.7f, 100.0f, 22.0f, 4.7f, 4.7f, 1.0f, 1.0f, 1.0f, 1.0f, 10.0f, 10.0f, 50.0f, 50.0f, 300.0f, 10000.0f, 1.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 11
enum { P_VOL, P_BAL, P_TEX, P_OCT, P_BOOST, P_K_ND, P_K_C1, P_K_C2, P_K_H, P_K_RS, P_SUPPLY };
#define NET_N 18
#define NET_M 7
#define NET_P 7
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define COFFMAX 1
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 7
#define CMASK { { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 7, OS_LOG2 };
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
    popt(p[P_K_C2], 0.01f, 10.0f, 1.0f, &r[M_C2]);
    popt(p[P_K_H], 50.0f, 900.0f, 1.0f, &r[M_H]);
    popt(p[P_K_RS], 0.1f, 50.0f, 1.0f, &r[M_RS]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: whole fuzz | nodes 1 IN 2 i 3 b1 4 VA 5 e1 6 p 7 b 8 c 9 e 10 x 11 t 12 l 13 f 14 s 15 o 16 q 17 r 18 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 18);
    net_in(1, 1.0f, 0.0f);
    net_rail(4, va, 1e-6f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 3, r[M_C1]);
    net_res(4, 3, r[M_R1]);
    net_res(3, 0, r[M_R2]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_HD]);
    net_res(5, 0, r[M_R3]);
    net_cap(5, 6, r[M_C2]);
    net_res(6, 7, r[M_R4]);
    net_res(8, 7, r[M_R5]);
    net_res(4, 8, r[M_R6]);
    net_res(9, 0, r[M_R7]);
    net_cap(9, 0, r[M_C3] + r[M_C4]);
    net_cap(8, 10, r[M_C5]);
    net_dio(CJ, 10, 11, d_ND[0], d_ND[1]);
    net_dio(CJ, 12, 10, d_ND[0], d_ND[1]);
    net_res(11, 13, pot((r[M_PT] * k_lin(p[P_TEX]))));
    net_res(13, 12, r[M_R8]);
    net_cap(13, 7, r[M_C6]);
    net_res(4, 13, r[M_R9]);
    net_res(13, 0, r[M_R10]);
    net_bjta(1, 4, 11, 14, 2e-11f, r[M_HD]);
    net_bjta(1, 15, 12, 14, 2e-11f, r[M_HD]);
    net_res(14, 0, pot((r[M_R12] + (r[M_PO] * (1.0f - k_lin(p[P_OCT]))))));
    net_res(4, 15, r[M_R11]);
    net_cap(15, 16, r[M_C7]);
    net_cap(5, 17, r[M_C8]);
    net_res(17, 0, r[M_R14]);
    net_res(16, 0, r[M_R13]);
    net_res(17, 18, pot((r[M_PB] * k_lin(p[P_BAL]))));
    net_res(18, 16, pot((r[M_PB] * (1.0f - k_lin(p[P_BAL])))));
    net_res(18, 0, pot(k_ifgt(p[P_BOOST], 0.5f, 12.4f, r[M_PV])));
    net_bjta(1, 8, 7, 9, 2e-11f, r[M_H]);
    net_bjtc(1, 8, 7, 9, 2e-11f, 5.0f);
    net_finish(&S.s[0], 6, 18, 1.0f, full, 0);

    /* 2: booster, Volume | nodes 1 IN 2 b 3 c 4 e 5 k 6 v */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C9]);
    net_rail(2, va, r[M_R15]);
    net_res(2, 0, r[M_R16]);
    net_bjta(1, 3, 2, 4, 2e-11f, r[M_H]);
    net_rail(3, va, r[M_R18]);
    net_res(4, 0, r[M_R17]);
    net_cap(3, 5, (r[M_C10] * k_ifgt(p[P_BOOST], 0.5f, 1.0f, 0.0f)));
    net_res(1, 5, pot(k_ifgt(p[P_BOOST], 0.5f, 10000000.0f, 0.01f)));
    net_res(5, 6, pot(((r[M_PV] * k_ifgt(p[P_BOOST], 0.5f, (1.0f - k_lin(p[P_VOL])), 0.0f)) + 0.001f)));
    net_res(6, 0, pot((r[M_PV] * k_ifgt(p[P_BOOST], 0.5f, k_lin(p[P_VOL]), 1.0f))));
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_finish(&S.s[1], 1, 6, 1.5f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 7, newton0, (const uint32_t[]){ 115, 122, 122, 114, 114, 118, 114 },
                         (const uint32_t[]){ 1, 127, 96, 6, 127, 127, 127 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64 }, 1u, 1u, 114u, 127u, 0, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 2, newton1, (const uint32_t[]){ 1, 3 },
                         (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 1, 2 }, 3u, 1u, 2u, 3u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
