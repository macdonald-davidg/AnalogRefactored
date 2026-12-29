/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Big Brit: written by firmware/circuits/kit.py from specs/big_brit.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_PG, M_PT, M_PV, M_QB, M_QV, M_RL, M_RH, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 47.0f, 10.0f, 1000.0f, 1000.0f, 4.7f, 470.0f, 200.0f, 22.0f, 470.0f, 1000.0f, 1000.0f, 1000.0f, 4.7f, 22.0f, 12.0f, 200.0f, 0.047f, 0.0001f, 0.22f, 4.7f, 0.022f, 0.047f, 0.00047f, 0.0002f, 4.7e-05f, 0.00022f, 0.0047f, 0.047f, 4.7e-05f, 10.0f, 2.2f, 0.033f, 0.0033f, 1000.0f, 100.0f, 100.0f, 1.125f, -1.37f, 2500.0f, 140.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_VOL, P_TONE, P_DRIVE, P_VOICE, P_BRIGHT, P_K_C12, P_K_C7, P_K_C16, P_K_C17, P_K_R3, P_K_QV, P_SUPPLY };
#define NET_N 11
#define NET_M 7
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
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CF, CF, CF, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 3 }, { 0, 2 } }
#define CTYPE { CF, CF }
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 4
#define CMASK { { 2, 0, 0, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 2 }, { 0, 0, 0, 3 } }
#define CTYPE { CF, CF, CF, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[4]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 3, OS_LOG2 };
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
    popt(p[P_K_C12], 1.0f, 470.0f, 0.001f, &r[M_C12]);
    popt(p[P_K_C7], 20.0f, 5000.0f, 1e-06f, &r[M_C7]);
    popt(p[P_K_C16], 1.0f, 220.0f, 0.001f, &r[M_C16]);
    popt(p[P_K_C17], 0.1f, 22.0f, 0.001f, &r[M_C17]);
    popt(p[P_K_R3], 1.0f, 47.0f, 1.0f, &r[M_R3]);
    popt(p[P_K_QV], 0.3f, 3.0f, -1.0f, &r[M_QV]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.3f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float l_V1 = ((fsqrt((1.0f + (((4.0f * r[M_QB]) * r[M_R3]) * __builtin_fabsf(r[M_QV])))) - 1.0f) / ((2.0f * r[M_QB]) * r[M_R3]));
    const float l_I1 = ((r[M_QB] * l_V1) * l_V1);
    const float l_G1 = ((1.0f / ((2.0f * r[M_QB]) * l_V1)) + 0.0f);
    const float l_E1 = k_min(k_max((((va / 2.0f) + __builtin_fabsf(r[M_QV])) - (l_V1 * 0.5f)), 0.5f), (va - 0.5f));
    const float l_V2 = __builtin_fabsf(r[M_QV]);
    const float l_I2 = ((r[M_QB] * l_V2) * l_V2);
    const float l_G2 = ((1.0f / ((2.0f * r[M_QB]) * l_V2)) + 0.0f);
    const float l_E2 = k_min(k_max((((va / 2.0f) + __builtin_fabsf(r[M_QV])) - (l_V2 * 0.5f)), 0.5f), (va - 0.5f));

    /* 1: first pair | nodes 1 IN 2 a 3 g 4 d 5 s 6 e */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 0, r[M_R1]);
    net_res(2, 3, r[M_R2]);
    net_cap(3, 0, r[M_C2]);
    net_fet(1, 4, 3, 5, r[M_QB], r[M_QV]);
    net_res(5, 0, r[M_R3]);
    net_res(4, 5, r[M_RL]);
    net_rail(4, va, r[M_RL]);
    net_rail(6, va, ((l_G1 * va) / l_E1));
    net_res(6, 0, ((l_G1 * va) / (va - l_E1)));
    net_ind(6, 4, ((l_G1 * 500.0f) * (r[M_C3] + k_ifgt(p[P_VOICE], 0.5f, 0.0f, r[M_C4]))));
    net_res(4, 0, 500.0f);
    net_jsat(4, 4, 0, r[M_QB], ((va - l_V1) - (l_I1 * 0.0f)));
    net_dio(CJ, 3, 5, 2.52e-06f, 1.752f);
    net_finish(&S.s[0], 3, 4, 1.0f, full, 0);

    /* 2: follower, Voice, Gain | nodes 1 IN 2 VA 3 s 4 p 5 q 6 r 7 t 8 w 9 b 10 v 11 g */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 11);
    net_in(1, 1.0f, ((va / 2.0f) + 1.064f));
    net_rail(2, va, 1e-6f);
    net_fet(1, 2, 1, 3, r[M_QB], r[M_QV]);
    net_res(3, 0, r[M_R6]);
    net_cap(3, 4, r[M_C6]);
    net_res(4, 5, r[M_R7]);
    net_cap(4, 5, r[M_C7]);
    net_res(5, 0, r[M_R8]);
    net_cap(5, 0, r[M_C8]);
    net_cap(3, 6, r[M_C5]);
    net_res(6, 7, pot(k_ifgt(p[P_VOICE], 0.5f, 0.01f, 100000.0f)));
    net_res(5, 7, pot(k_ifgt(p[P_VOICE], 0.5f, 100000.0f, 0.01f)));
    net_res(7, 8, pot(((r[M_PG] * (1.0f - k_alog(p[P_DRIVE]))) + 0.01f)));
    net_res(8, 9, pot(((r[M_PG] * k_alog(p[P_DRIVE])) + 0.01f)));
    net_res(9, 0, r[M_R9]);
    net_cap(7, 8, (r[M_C9] + k_ifgt(p[P_BRIGHT], 0.5f, k_ifgt(p[P_BRIGHT], 1.5f, r[M_C11], r[M_C10]), 0.0f)));
    net_cap(8, 10, r[M_C12]);
    net_res(10, 11, r[M_R10]);
    net_res(11, 0, r[M_R11]);
    net_cap(11, 0, r[M_C13]);
    net_finish(&S.s[1], 2, 8, 1.0f, full, 0);

    /* 3: second pair | nodes 1 IN 2 v 3 g 4 d 5 e */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C12]);
    net_res(2, 3, r[M_R10]);
    net_res(3, 0, r[M_R11]);
    net_cap(3, 0, r[M_C13]);
    net_fet(1, 4, 3, 0, r[M_QB], r[M_QV]);
    net_res(4, 0, r[M_RH]);
    net_rail(4, va, r[M_RH]);
    net_rail(5, va, ((l_G2 * va) / l_E2));
    net_res(5, 0, ((l_G2 * va) / (va - l_E2)));
    net_ind(5, 4, ((l_G2 * 500.0f) * r[M_C14]));
    net_res(4, 0, 500.0f);
    net_jsat(4, 4, 0, r[M_QB], ((va - l_V2) - (l_I2 * 0.0f)));
    net_dio(CJ, 3, 0, 2.52e-06f, 1.752f);
    net_finish(&S.s[2], 3, 4, 1.0f, full, 0);

    /* 4: follower, Tone, Volume | nodes 1 IN 2 VA 3 s 4 a 5 b 6 m 7 x 8 u */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, va / 2.0f);
    net_rail(2, va, 1e-6f);
    net_fet(1, 2, 1, 3, r[M_QB], r[M_QV]);
    net_res(3, 0, r[M_R14]);
    net_short(3, 4, r[M_C15]);
    net_res(4, 5, r[M_R15]);
    net_cap(5, 6, r[M_C16]);
    net_res(6, 0, r[M_R16]);
    net_res(5, 7, r[M_R17]);
    net_res(7, 6, pot(((r[M_PT] * (1.0f - k_lin(p[P_TONE]))) + 0.01f)));
    net_res(6, 0, pot(((r[M_PT] * k_lin(p[P_TONE])) + 0.01f)));
    net_cap(7, 0, r[M_C17]);
    net_res(7, 8, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(8, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_finish(&S.s[3], 2, 8, 0.7f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 4, newton0, (const uint32_t[]){ 7, 7, 4, 7 },
                         (const uint32_t[]){ 8, 8, 15 },
                         (const uint32_t[]){ 1, 2, 4 }, 11u, 3u, 4u, 15u, 0, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 2, newton1, (const uint32_t[]){ 127, 0 },
                         (const uint32_t[]){ 3, 3, 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64 }, 3u, 0u, 127u, 3u, 0, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 4, newton2, (const uint32_t[]){ 3, 7, 4, 3 },
                         (const uint32_t[]){ 8, 8, 7 },
                         (const uint32_t[]){ 1, 2, 4 }, 11u, 3u, 4u, 7u, 0, 1);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 2, newton1, (const uint32_t[]){ 3, 0 },
                         (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 1, 2 }, 3u, 0u, 3u, 3u, 0, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
    run3(&S.s[3], x, n);
}
