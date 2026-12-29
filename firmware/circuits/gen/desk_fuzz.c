/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Desk Fuzz: written by firmware/circuits/kit.py from specs/desk_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_PT, M_PG, M_PC, M_PL, M_LM, M_H, M_HG, M_LK, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 220.0f, 5.6f, 5.6f, 0.068f, 0.47f, 5.6f, 4.7f, 5.6f, 15.0f, 33.0f, 1.0f, 56.0f, 33.0f, 10.0f, 1.0f, 0.00033f, 100.0f, 100.0f, 100.0f, 0.001f, 0.33f, 330.0f, 100.0f, 1.0f, 250.0f, 10.0f, 100.0f, 8.0f, 450.0f, 80.0f, 0.1f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_VOL, P_GAIN, P_CUT, P_MODE, P_TRIM, P_K_C8, P_K_C7, P_K_LM, P_K_HG, P_K_LK, P_K_RS, P_SUPPLY };
#define NET_N 16
#define NET_M 9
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
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[1]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 9, OS_LOG2 };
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
    popt(p[P_K_C8], 10.0f, 2200.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_C7], 0.1f, 47.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_LM], 0.2f, 40.0f, 1.0f, &r[M_LM]);
    popt(p[P_K_HG], 20.0f, 300.0f, 1.0f, &r[M_HG]);
    popt(p[P_K_LK], 10.0f, 1000.0f, 0.001f, &r[M_LK]);
    popt(p[P_K_RS], 0.1f, 50.0f, 1.0f, &r[M_RS]);
    popt(p[P_SUPPLY], 7.0f, 24.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VD = ((va * r[M_R13]) / (r[M_R12] + r[M_R13]));

    /* 1: two transistors in a loop, transformer, Level | nodes 1 IN 2 i 3 b 4 c 5 e 6 j 7 t 8 s 9 e2 10 z 11 c2 12 f 13 g 14 q 15 y 16 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 16);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 3, r[M_C1] + r[M_C2]);
    net_cap(3, 0, r[M_C3]);
    net_rail(3, v_VD, r[M_R1]);
    net_rail(4, va, (r[M_R3] + (r[M_R11] * 0.0f)));
    net_res(5, 6, r[M_R2]);
    net_cap(5, 6, r[M_C4]);
    net_res(6, 7, pot(((r[M_PT] * (1.0f - k_lin(p[P_TRIM]))) + 0.001f)));
    net_res(7, 0, r[M_R4]);
    net_cap(6, 8, r[M_C5]);
    net_res(8, 7, pot(k_ifgt(p[P_MODE], 1.5f, 0.001f, k_ifgt(p[P_MODE], 0.5f, r[M_R5], 1000000.0f))));
    net_rail(9, va, r[M_R7]);
    net_cap(0, 9, r[M_C8]);
    net_res(9, 10, pot((r[M_PC] * k_alog(p[P_CUT]))));
    net_cap(0, 10, r[M_C9]);
    net_res(11, 0, r[M_R6]);
    net_cap(11, 12, r[M_C6]);
    net_cap(12, 6, r[M_C7]);
    net_res(12, 13, r[M_R8]);
    net_res(13, 6, pot((r[M_PG] * k_alog(p[P_GAIN]))));
    net_short(11, 14, r[M_C10]);
    net_res(14, 15, r[M_R9]);
    net_res(15, 0, r[M_R10]);
    net_ind(15, 0, r[M_LM]);
    net_res(15, 16, pot((r[M_PL] * (1.0f - k_alog(p[P_VOL])))));
    net_res(16, 0, pot((r[M_PL] * k_alog(p[P_VOL]))));
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_bjta(-1, 11, 4, 9, 0.0055f, r[M_HG]);
    net_bjtc(-1, 11, 4, 9, 0.0055f, (r[M_HG] + 1.0f) * 0.0055f / k_max(r[M_LK] - 0.0055f, 0.000275f));
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[0], 3, 16, 1.2f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 9, 4, newton0, (const uint32_t[]){ 463, 48, 456, 3 },
                         (const uint32_t[]){ 9, 9, 9, 15, 6, 6, 15, 15, 15 },
                         (const uint32_t[]){ 1, 2, 4, 456, 16, 32, 456, 456, 456 }, 9u, 3u, 456u, 15u, 0, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
