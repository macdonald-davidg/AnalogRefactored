/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Bass Combo: written by firmware/circuits/kit.py from specs/bass_combo.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R25, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_PG, M_PT, M_PB, M_PV, M_QB, M_QV, M_RA, M_RB, M_RC, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 100.0f, 470.0f, 10.0f, 1.0f, 1000.0f, 1000.0f, 22.0f, 100.0f, 4.7f, 1.0f, 1000.0f, 1000.0f, 100.0f, 10.0f, 120.0f, 10.0f, 1.8f, 1.0f, 1000.0f, 1000.0f, 3.9f, 2.2f, 1000.0f, 0.1f, 0.0047f, 1.0f, 0.068f, 0.00015f, 1.0f, 0.1f, 0.00068f, 0.001f, 0.0047f, 0.0047f, 1.0f, 22.0f, 4.7e-05f, 2.2f, 0.0047f, 0.0047f, 1000.0f, 1000.0f, 1000.0f, 250.0f, 7.0f, -1.2f, 900.0f, 450.0f, 200.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_VOL, P_BASS, P_TREBLE, P_DRIVE, P_MODE, P_K_C4, P_K_C5, P_K_C8, P_K_C10, P_K_C16, P_K_R4, P_K_QV, P_SUPPLY };
#define NET_N 13
#define NET_M 6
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
static struct { net_t s[3]; int ver; } S;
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
    popt(p[P_K_C4], 0.5f, 470.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C4], 0.5f, 470.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C5], 10.0f, 5000.0f, 1e-06f, &r[M_C5]);
    popt(p[P_K_C8], 50.0f, 5000.0f, 1e-06f, &r[M_C8]);
    popt(p[P_K_C10], 0.5f, 100.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_C16], 0.1f, 47.0f, 0.001f, &r[M_C16]);
    popt(p[P_K_C16], 0.1f, 47.0f, 0.001f, &r[M_C17]);
    popt(p[P_K_R4], 1.0f, 47.0f, 1.0f, &r[M_R4]);
    popt(p[P_K_QV], 0.3f, 3.0f, -1.0f, &r[M_QV]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.3f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float l_V1 = ((fsqrt((1.0f + (((4.0f * r[M_QB]) * r[M_R4]) * __builtin_fabsf(r[M_QV])))) - 1.0f) / ((2.0f * r[M_QB]) * r[M_R4]));
    const float l_I1 = ((r[M_QB] * l_V1) * l_V1);
    const float l_M1 = (1.0f + (((2.0f * r[M_QB]) * l_V1) * r[M_R5]));
    const float l_G1 = (1.0f / ((2.0f * r[M_QB]) * l_V1));
    const float l_E1 = k_min(k_max((((((va / 2.0f) + __builtin_fabsf(r[M_QV])) - l_V1) - (l_I1 * r[M_R5])) + ((l_M1 * l_V1) * 0.5f)), 0.5f), (va - 0.3f));
    const float l_V2 = ((fsqrt((1.0f + (((4.0f * r[M_QB]) * r[M_R10]) * __builtin_fabsf(r[M_QV])))) - 1.0f) / ((2.0f * r[M_QB]) * r[M_R10]));
    const float l_I2 = ((r[M_QB] * l_V2) * l_V2);
    const float l_M2 = (1.0f + (((2.0f * r[M_QB]) * l_V2) * r[M_R11]));
    const float l_G2 = (1.0f / ((2.0f * r[M_QB]) * l_V2));
    const float l_E2 = k_min(k_max((((((va / 2.0f) + __builtin_fabsf(r[M_QV])) - l_V2) - (l_I2 * r[M_R11])) + ((l_M2 * l_V2) * 0.5f)), 0.5f), (va - 0.3f));
    const float l_V3 = ((fsqrt((1.0f + (((4.0f * r[M_QB]) * r[M_R18]) * __builtin_fabsf(r[M_QV])))) - 1.0f) / ((2.0f * r[M_QB]) * r[M_R18]));
    const float l_I3 = ((r[M_QB] * l_V3) * l_V3);
    const float l_M3 = (1.0f + (((2.0f * r[M_QB]) * l_V3) * r[M_R19]));
    const float l_G3 = (1.0f / ((2.0f * r[M_QB]) * l_V3));
    const float l_E3 = k_min(k_max((((((va / 2.0f) + __builtin_fabsf(r[M_QV])) - l_V3) - (l_I3 * r[M_R19])) + ((l_M3 * l_V3) * 0.5f)), 0.5f), (va - 0.3f));

    /* 1: first pair, Gain | nodes 1 IN 2 a 3 g 4 f 5 d 6 s 7 o 8 cc 9 t 10 w 11 b */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 11);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R2]);
    net_res(3, 0, r[M_R25]);
    net_res(3, 4, pot((r[M_R3] + k_ifgt(p[P_MODE], 0.5f, 0.0f, 100000.0f))));
    net_cap(4, 5, r[M_C2]);
    net_fet(1, 5, 3, 6, r[M_QB] * l_M1, r[M_QV]);
    net_res(6, 0, r[M_R4] / l_M1);
    net_res(5, 6, r[M_RA] / l_M1);
    net_res(7, 5, 0.01f);
    net_rail(5, va, r[M_RA]);
    net_rail(8, va, ((l_G1 * va) / l_E1));
    net_res(8, 0, ((l_G1 * va) / (va - l_E1)));
    net_ind(8, 5, ((l_G1 * 500.0f) * r[M_C3]));
    net_res(5, 0, 500.0f / l_M1);
    net_jsat(5, 5, 0, r[M_QB], ((va - l_V1) - (l_I1 * r[M_R5])));
    net_cap(7, 9, r[M_C4]);
    net_res(9, 10, pot(((r[M_PG] * (1.0f - k_alog(p[P_DRIVE]))) + 0.01f)));
    net_res(10, 11, pot(((r[M_PG] * k_alog(p[P_DRIVE])) + 0.01f)));
    net_res(11, 0, r[M_R8]);
    net_cap(9, 10, r[M_C5]);
    net_dio(CJ, 3, 6, 2.52e-06f, 1.752f);
    net_finish(&S.s[0], 3, 10, 1.0f, full, 0);

    /* 2: second pair, Bass and Treble | nodes 1 IN 2 g 3 d 4 s 5 o 6 cc 7 x 8 a 9 w 10 e 11 y 12 m 13 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 13);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R9]);
    net_res(2, 0, 1000000.0f);
    net_fet(1, 3, 2, 4, r[M_QB] * l_M2, r[M_QV]);
    net_res(4, 0, r[M_R10] / l_M2);
    net_res(3, 4, r[M_RB] / l_M2);
    net_res(5, 3, 0.01f);
    net_rail(3, va, r[M_RB]);
    net_rail(6, va, ((l_G2 * va) / l_E2));
    net_res(6, 0, ((l_G2 * va) / (va - l_E2)));
    net_ind(6, 3, ((l_G2 * 500.0f) * r[M_C6]));
    net_res(3, 0, 500.0f / l_M2);
    net_jsat(3, 3, 0, r[M_QB], ((va - l_V2) - (l_I2 * r[M_R11])));
    net_cap(5, 7, r[M_C7]);
    net_cap(7, 8, r[M_C8]);
    net_res(8, 9, pot(((r[M_PT] * (1.0f - k_alog(p[P_TREBLE]))) + 0.01f)));
    net_res(9, 10, pot(((r[M_PT] * k_alog(p[P_TREBLE])) + 0.01f)));
    net_cap(10, 0, r[M_C11]);
    net_res(7, 11, r[M_R14]);
    net_res(11, 12, pot(((r[M_PB] * (1.0f - k_alog(p[P_BASS]))) + 0.01f)));
    net_res(12, 13, pot(((r[M_PB] * k_alog(p[P_BASS])) + 0.01f)));
    net_cap(11, 12, r[M_C9]);
    net_cap(12, 13, r[M_C10]);
    net_res(13, 0, r[M_R15]);
    net_res(12, 9, r[M_R16]);
    net_dio(CJ, 2, 4, 2.52e-06f, 1.752f);
    net_finish(&S.s[1], 3, 9, 1.0f, full, 0);

    /* 3: third pair, Volume | nodes 1 IN 2 g 3 d 4 s 5 o 6 cc 7 k 8 p 9 q 10 x 11 u */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 11);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R17]);
    net_res(2, 0, 1000000.0f);
    net_fet(1, 3, 2, 4, r[M_QB] * l_M3, r[M_QV]);
    net_res(4, 0, r[M_R18] / l_M3);
    net_res(3, 4, r[M_RC] / l_M3);
    net_res(5, 3, 0.01f);
    net_rail(3, va, r[M_RC]);
    net_rail(6, va, ((l_G3 * va) / l_E3));
    net_res(6, 0, ((l_G3 * va) / (va - l_E3)));
    net_ind(6, 3, ((l_G3 * 500.0f) * r[M_C12]));
    net_res(3, 0, 500.0f / l_M3);
    net_jsat(3, 3, 0, r[M_QB], ((va - l_V3) - (l_I3 * r[M_R19])));
    net_res(4, 7, pot((k_ifgt(p[P_MODE], 0.5f, 1000.0f, 0.01f) / l_M3)));
    net_cap(7, 0, r[M_C13] * l_M3);
    net_cap(5, 0, r[M_C14]);
    net_short(5, 8, r[M_C15]);
    net_res(8, 9, r[M_R22]);
    net_cap(9, 0, r[M_C16]);
    net_res(9, 10, r[M_R23]);
    net_cap(10, 0, r[M_C17]);
    net_res(10, 11, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(11, 0, pot(((r[M_PV] * k_alog(p[P_VOL])) + 0.001f)));
    net_dio(CJ, 2, 4, 2.52e-06f, 1.752f);
    net_finish(&S.s[2], 3, 11, 0.3f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 4, newton0, (const uint32_t[]){ 31, 31, 31, 31 },
                         (const uint32_t[]){ 15, 15, 15, 15, 15 },
                         (const uint32_t[]){ 31, 31, 31, 31, 31 }, 15u, 31u, 31u, 15u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 4, newton0, (const uint32_t[]){ 63, 63, 63, 63 },
                         (const uint32_t[]){ 15, 15, 15, 15, 15, 15 },
                         (const uint32_t[]){ 63, 63, 63, 63, 63, 63 }, 11u, 0u, 63u, 15u, 0, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 4, newton0, (const uint32_t[]){ 31, 31, 31, 31 },
                         (const uint32_t[]){ 15, 15, 15, 15, 15 },
                         (const uint32_t[]){ 31, 31, 31, 31, 31 }, 11u, 0u, 31u, 15u, 0, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}
