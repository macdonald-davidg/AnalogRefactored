/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Chime: written by firmware/circuits/kit.py from specs/chime.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R12, M_R13, M_R14, M_R15, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_PG, M_PT, M_PV, M_QB, M_QV, M_RO, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 220.0f, 68.0f, 10.0f, 8.2f, 100.0f, 470.0f, 680.0f, 1.0f, 1.0f, 56.0f, 470.0f, 1.0f, 1.0f, 10.0f, 100.0f, 62.0f, 12.0f, 1.0f, 2200.0f, 2200.0f, 4.7f, 8.2f, 0.0047f, 4.7e-05f, 47.0f, 0.01f, 0.1f, 2.2f, 0.1f, 0.00047f, 22.0f, 0.22f, 4.7e-05f, 0.022f, 0.022f, 1.0f, 1.0f, 0.001f, 5.0f, 1000.0f, 250.0f, 7.0f, -1.2f, 160.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 10
enum { P_VOL, P_TONE, P_DRIVE, P_K_C1, P_K_C8, P_K_C11, P_K_C12, P_K_C16, P_K_QV, P_SUPPLY };
#define NET_N 21
#define NET_M 8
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
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CF, CF, CF, CJ }
#define CIDLE 1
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
    popt(p[P_K_C1], 0.5f, 220.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C8], 50.0f, 9900.0f, 1e-06f, &r[M_C8]);
    popt(p[P_K_C11], 10.0f, 2000.0f, 1e-06f, &r[M_C11]);
    popt(p[P_K_C12], 1.0f, 220.0f, 0.001f, &r[M_C12]);
    popt(p[P_K_C12], 1.0f, 220.0f, 0.001f, &r[M_C13]);
    popt(p[P_K_C16], 0.1f, 47.0f, 0.001f, &r[M_C16]);
    popt(p[P_K_QV], 0.3f, 3.0f, -1.0f, &r[M_QV]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.3f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float l_V1 = ((fsqrt((1.0f + (((4.0f * r[M_QB]) * r[M_R8]) * __builtin_fabsf(r[M_QV])))) - 1.0f) / ((2.0f * r[M_QB]) * r[M_R8]));
    const float l_I1 = ((r[M_QB] * l_V1) * l_V1);
    const float l_M1 = (1.0f + (((2.0f * r[M_QB]) * l_V1) * r[M_R9]));
    const float l_G1 = (1.0f / ((2.0f * r[M_QB]) * l_V1));
    const float l_E1 = k_min(k_max((((((va / 2.0f) + __builtin_fabsf(r[M_QV])) - l_V1) - (l_I1 * r[M_R9])) + ((l_M1 * l_V1) * 0.5f)), 0.5f), (va - 0.3f));
    const float l_V2 = ((fsqrt((1.0f + (((4.0f * r[M_QB]) * r[M_R14]) * __builtin_fabsf(r[M_QV])))) - 1.0f) / ((2.0f * r[M_QB]) * r[M_R14]));
    const float l_I2 = ((r[M_QB] * l_V2) * l_V2);
    const float l_M2 = (1.0f + (((2.0f * r[M_QB]) * l_V2) * r[M_R15]));
    const float l_G2 = (1.0f / ((2.0f * r[M_QB]) * l_V2));
    const float l_E2 = k_min(k_max((((((va / 2.0f) + __builtin_fabsf(r[M_QV])) - l_V2) - (l_I2 * r[M_R15])) + ((l_M2 * l_V2) * 0.5f)), 0.5f), (va - 0.3f));

    /* 1: transistor, Gain | nodes 1 IN 2 b 3 c 4 x 5 y 6 v */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_rail(2, va, r[M_R1]);
    net_res(2, 0, r[M_R2]);
    net_cap(3, 2, r[M_C2]);
    net_bjta(1, 3, 2, 4, 2e-11f, 200.0f);
    net_rail(3, va, r[M_R3]);
    net_res(4, 0, r[M_R4]);
    net_cap(4, 5, r[M_C3]);
    net_res(5, 0, pot(((r[M_PG] * (1.0f - k_rlog(p[P_DRIVE]))) + 0.01f)));
    net_cap(3, 6, r[M_C4]);
    net_res(6, 0, r[M_R5] + 10.0f);
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_finish(&S.s[0], 1, 3, 1.0f, full, 0);

    /* 2: first pair | nodes 1 IN 2 v 3 g 4 f 5 d 6 s 7 o 8 cc 9 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C4]);
    net_res(2, 3, r[M_R5]);
    net_res(3, 0, r[M_R6]);
    net_res(3, 4, r[M_R7]);
    net_cap(4, 5, r[M_C5]);
    net_fet(1, 5, 3, 6, r[M_QB] * l_M1, r[M_QV]);
    net_res(6, 0, r[M_R8] / l_M1);
    net_cap(6, 0, r[M_C6] * l_M1);
    net_res(5, 6, r[M_RO] / l_M1);
    net_res(7, 5, 0.01f);
    net_rail(5, va, r[M_RO]);
    net_rail(8, va, ((l_G1 * va) / l_E1));
    net_res(8, 0, ((l_G1 * va) / (va - l_E1)));
    net_ind(8, 5, ((l_G1 * 500.0f) * r[M_C7]));
    net_res(5, 0, 500.0f / l_M1);
    net_jsat(5, 5, 0, r[M_QB], ((va - l_V1) - (l_I1 * r[M_R9])));
    net_cap(7, 9, r[M_C8]);
    net_res(9, 0, r[M_R12] + r[M_R13]);
    net_dio(CJ, 3, 6, 2.52e-06f, 1.752f);
    net_finish(&S.s[1], 3, 7, 1.0f, full, 0);

    /* 3: second pair, Tone, follower, Volume | nodes 1 IN 2 w 3 g 4 d 5 s 6 o 7 cc 8 p 9 t 10 m 11 k 12 q 13 z 14 n 15 gf 16 i 17 sf 18 a 19 j 20 u */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 20);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C8]);
    net_res(2, 3, r[M_R12]);
    net_res(3, 0, r[M_R13]);
    net_fet(1, 4, 3, 5, r[M_QB] * l_M2, r[M_QV]);
    net_res(5, 0, r[M_R14] / l_M2);
    net_cap(5, 0, r[M_C9] * l_M2);
    net_res(4, 5, r[M_RO] / l_M2);
    net_res(6, 4, 0.01f);
    net_rail(4, va, r[M_RO]);
    net_rail(7, va, ((l_G2 * va) / l_E2));
    net_res(7, 0, ((l_G2 * va) / (va - l_E2)));
    net_ind(7, 4, ((l_G2 * 500.0f) * r[M_C10]));
    net_res(4, 0, 500.0f / l_M2);
    net_jsat(4, 4, 0, r[M_QB], ((va - l_V2) - (l_I2 * r[M_R15])));
    net_res(6, 8, r[M_R18]);
    net_cap(8, 9, r[M_C11]);
    net_res(9, 10, pot(((r[M_PT] * (1.0f - k_alog(p[P_TONE]))) + 0.01f)));
    net_res(10, 11, pot(((r[M_PT] * k_alog(p[P_TONE])) + 0.01f)));
    net_res(8, 12, r[M_R19]);
    net_cap(12, 11, r[M_C12]);
    net_res(11, 13, r[M_R20]);
    net_cap(12, 13, r[M_C13]);
    net_res(13, 0, r[M_R21]);
    net_short(10, 14, r[M_C14]);
    net_res(14, 15, r[M_R22]);
    net_res(15, 0, r[M_R23]);
    net_rail(15, va, r[M_R24]);
    net_opamp(15, 16, 16);
    net_res(16, 17, 0.18f);
    net_res(17, 0, r[M_R25]);
    net_cap(17, 18, r[M_C15]);
    net_res(18, 19, r[M_R26]);
    net_cap(19, 0, r[M_C16]);
    net_res(19, 20, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(20, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_dio(CJ, 3, 5, 2.52e-06f, 1.752f);
    net_finish(&S.s[2], 3, 20, 0.5f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 2, newton0, (const uint32_t[]){ 15, 11 },
                         (const uint32_t[]){ 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 3u, 11u, 11u, 3u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 4, newton1, (const uint32_t[]){ 31, 31, 31, 31 },
                         (const uint32_t[]){ 15, 15, 15, 15, 15 },
                         (const uint32_t[]){ 31, 31, 31, 31, 31 }, 15u, 31u, 31u, 15u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 8, 4, newton1, (const uint32_t[]){ 47, 63, 62, 63 },
                         (const uint32_t[]){ 8, 15, 15, 15, 7, 15, 15, 15 },
                         (const uint32_t[]){ 1, 62, 62, 62, 62, 62, 126, 190 }, 11u, 1u, 254u, 15u, 0, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}
