/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Full Drive 2: written by firmware/circuits/kit.py from specs/full_drive_2.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_C1, M_C2, M_C3, M_C4, M_C5, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_C20L, M_PG, M_PS, M_PL, M_BJ, M_VP, M_NU, M_ND, M_C19, M_CIN, M_DH, M_CP, M_PLC, M_R9L, M_C7L, M_PO, M_CN9, M_C20, M_RLS, M_RLP, M_RM1, M_RM3, M_RMS, M_RMB, M_RME, M_RMG, M_CM1, M_CM2, M_PM, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 33.0f, 1000.0f, 3.3f, 2.7f, 10.0f, 1.2f, 0.82f, 1.5f, 12.0f, 39.0f, 10.0f, 12.0f, 5.1f, 2.2f, 150.0f, 3.3f, 1.2f, 43.0f, 10.0f, 22.0f, 4.7f, 22.0f, 5.1f, 1.0f, 150.0f, 0.068f, 0.022f, 0.00015f, 0.082f, 2.2f, 0.0027f, 0.082f, 0.001f, 0.022f, 0.027f, 0.1f, 0.0082f, 0.001f, 0.0082f, 0.0047f, 0.082f, 1.0f, 0.1f, 250.0f, 50.0f, 50.0f, 0.320304f, 3.06f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.22f, 25.0f, 2.2f, 0.22f, 25.0f, 1.0f, 1.0f, 1.2f, 150.0f, 3.3f, 0.1f, 0.1f, 100.0f, 10.0f, 1.2f, 0.068f, 0.0027f, 50.0f },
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
enum { P_DRIVE, P_SPEC, P_LEVEL, P_CUT, P_MID, P_ODC, P_BOOST, P_K_NU, P_K_ND, P_K_DH, P_K_C3, P_K_C2, P_K_C13, P_SUPPLY };
#define NET_N 26
#define NET_M 13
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
#define NET_OPSOFF
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CF }
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 2 }, { 3, 3, 2, 3 } }
#define CTYPE { CJ, CJ, CA, CA }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton3
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[4]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 2, OS_LOG2 };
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
    popt(p[P_K_C3], 10.0f, 2000.0f, 1e-06f, &r[M_C3]);
    popt(p[P_K_C2], 1.0f, 100.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C13], 1.0f, 50.0f, 0.001f, &r[M_C13]);
    popt(p[P_SUPPLY], 6.0f, 18.0f, 1.0f, &va);
    int n_DH = pick(p[P_K_DH], 8);
    const float *d_DH = dio[(n_DH ? n_DH : (int)r[M_DH]) - 1];
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    int n_NU = pick(p[P_K_NU], 8);
    const float *d_NU = dio[(n_NU ? n_NU : (int)r[M_NU]) - 1];
    va -= 0.45f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = ((va * 13.0f) / 23.0f);
    const float l_bo = k_powb(10.0f, (p[P_BOOST] / 20.0f));
    const float l_re = ((0.02585f * r[M_R16]) / (v_VB - 0.62f));
    const float l_rg = ((0.02585f * r[M_RME]) / (v_VB - 0.62f));

    /* 1: input transistor | nodes 1 IN 2 g 3 VA 4 s 5 c1 6 p1 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_rail(3, va, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_res(2, 0, r[M_R2]);
    net_jsat(3, 2, 4, r[M_BJ], 0.0f - r[M_VP]);
    net_res(4, 0, r[M_R3]);
    net_cap(4, 5, r[M_C1]);
    net_res(5, 6, r[M_R4]);
    net_cap(6, 0, r[M_C2]);
    net_rail(6, v_VB, r[M_R5]);
    net_finish(&S.s[0], 1, 6, 1.0f, full, 0);

    /* 2: clipper | nodes 1 IN 2 m1 3 o1 4 MID 5 l2 6 x 7 l1 8 l3 9 dx */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, v_VB);
    net_res(2, 5, pot(r[M_R7] / l_bo));
    net_cap(5, 0, r[M_C4] * l_bo);
    net_res(2, 6, pot(((r[M_PLC] * k_lin(p[P_CUT])) / l_bo)));
    net_cap(2, 6, r[M_CP] * l_bo);
    net_res(6, 7, pot(r[M_R8] / l_bo));
    net_cap(7, 0, r[M_C5] * l_bo);
    net_res(2, 8, pot((((r[M_PLC] * (1.0f - k_lin(p[P_CUT]))) + r[M_R9L]) / l_bo)));
    net_cap(8, 0, r[M_C7L] * l_bo);
    net_res(2, 3, pot(((r[M_PG] * k_alog(p[P_DRIVE])) + k_par(r[M_R6], (r[M_PG] * (1.0f - k_alog(p[P_DRIVE])))))));
    net_cap(2, 3, r[M_C3]);
    net_dio(CJ, 3, 9, d_NU[0], d_NU[1]);
    net_dio(CJ, 9, 3, d_ND[0], d_ND[1]);
    net_res(9, 2, pot((r[M_PO] * k_lin(p[P_ODC]))));
    net_rail(4, va / 2.0f, 1e-6f);
    net_opsat(1, 2, 3, 4, ((va / 2.0f) - 1.5f));
    net_dio(CA, 9, 2, 1.6e-17f, 2.0f);
    net_finish(&S.s[1], 2, 3, 1.0f, full, 0);

    /* 3: hard diodes, filter, Spectrum, Mid | nodes 1 IN 2 c6 3 h 4 n1 5 n8 6 n9 7 p2 8 m2 9 o2 10 MID 11 s1 12 w 13 q1 14 b 15 e 16 f 17 wm 18 q2 19 q3 20 b2 21 e2 22 f2 23 q4 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 23);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_CIN]);
    net_res(2, 3, r[M_R9]);
    net_cap(3, 0, r[M_C7] * 0.965f);
    net_dio(CA, 3, 0, d_DH[0], d_DH[1]);
    net_res(3, 0, 1000.0f);
    net_res(3, 4, r[M_R10]);
    net_cap(4, 5, r[M_C8]);
    net_cap(5, 0, r[M_C9]);
    net_res(5, 0, r[M_R12]);
    net_res(4, 6, r[M_R11]);
    net_cap(6, 7, r[M_CN9]);
    net_rail(7, v_VB, r[M_R18]);
    net_cap(7, 11, r[M_C10]);
    net_res(7, 11, r[M_R13]);
    net_res(11, 12, pot((r[M_PS] * k_lin(p[P_SPEC]))));
    net_res(12, 8, pot(((r[M_PS] * (1.0f - k_lin(p[P_SPEC]))) + r[M_R17])));
    net_cap(12, 0, r[M_C11]);
    net_cap(12, 13, r[M_C12]);
    net_cap(13, 14, r[M_C13]);
    net_res(13, 15, r[M_R14]);
    net_rail(14, v_VB, r[M_R15]);
    net_res(15, 0, r[M_R16]);
    net_opamp(14, 16, 16);
    net_res(16, 15, l_re);
    net_res(14, 15, 401.0f * l_re);
    net_res(8, 9, r[M_R20]);
    net_cap(8, 9, r[M_C14] * 0.965f);
    net_res(7, 17, pot((r[M_RM1] + (r[M_PM] * k_lin(p[P_MID])))));
    net_res(17, 8, pot((r[M_RM3] + (r[M_PM] * (1.0f - k_lin(p[P_MID]))))));
    net_cap(17, 18, r[M_CM1]);
    net_res(18, 19, r[M_RMS]);
    net_cap(19, 20, r[M_CM2]);
    net_res(19, 21, r[M_RMG]);
    net_rail(20, v_VB, r[M_RMB]);
    net_res(21, 0, r[M_RME]);
    net_opamp(20, 22, 22);
    net_res(22, 21, l_rg);
    net_res(20, 21, 401.0f * l_rg);
    net_cap(8, 23, r[M_C20]);
    net_res(23, 0, r[M_R19]);
    net_rail(10, va / 2.0f, 1e-6f);
    net_opsat(7, 8, 9, 10, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[2], 1, 9, 1.0f, full, 0);

    /* 4: treble stage, Level | nodes 1 IN 2 p3 3 m3 4 o3 5 MID 6 l4 7 l5 8 v1 9 v2 10 p4 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R21]);
    net_cap(2, 0, r[M_C15] * 0.965f);
    net_res(3, 6, r[M_R24]);
    net_cap(6, 0, r[M_C18]);
    net_res(3, 4, r[M_R22]);
    net_cap(3, 4, r[M_C16] * 0.965f);
    net_res(3, 7, r[M_R23]);
    net_cap(7, 4, r[M_C17]);
    net_short(4, 8, r[M_C19]);
    net_res(8, 9, pot(((r[M_PL] * (1.0f - k_alog(p[P_LEVEL]))) + r[M_RLS])));
    net_res(9, 0, pot((r[M_PL] * k_alog(p[P_LEVEL]))));
    net_res(9, 0, r[M_RLP]);
    net_cap(9, 10, r[M_C20L]);
    net_rail(10, v_VB, r[M_R25]);
    net_rail(5, va / 2.0f, 1e-6f);
    net_opsat(2, 3, 4, 5, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[3], 0, 10, 1.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton0, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 1, 2 }, 1u, 0u, 3u, 1u, 0, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 4, newton1, (const uint32_t[]){ 31, 31, 31, 0 },
                         (const uint32_t[]){ 4, 4, 4, 4, 7 },
                         (const uint32_t[]){ 1, 2, 4, 8, 31 }, 7u, 31u, 31u, 7u, 1, 2);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 13, 2, newton2, (const uint32_t[]){ 3583, 8191 },
                         (const uint32_t[]){ 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 3583, 3583, 3583, 3583, 3583, 3583, 3583, 3583, 3583, 8191, 3583, 3583, 7679 }, 3u, 8191u, 8191u, 3u, 1, 1);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 1, newton3, (const uint32_t[]){ 15 },
                         (const uint32_t[]){ 0, 1, 1, 1, 1 },
                         (const uint32_t[]){ 1, 3, 7, 11, 31 }, 1u, 31u, 31u, 1u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
    run3(&S.s[3], x, n);
}
