/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Tube Stage: written by firmware/circuits/kit.py from specs/tube_stage.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R4, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R14, M_R16, M_C1, M_C2, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_PD, M_PH, M_PL, M_PV, M_VH, M_TB, M_TV, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 1000.0f, 1.5f, 10.0f, 10.0f, 68.0f, 10.0f, 10.0f, 68.0f, 22.0f, 220.0f, 2.2f, 0.033f, 4.7e-05f, 4.7f, 0.00012f, 0.01f, 0.047f, 0.00033f, 0.1f, 0.047f, 0.047f, 500.0f, 500.0f, 100.0f, 100.0f, 33.0f, 5.38f, 0.0185f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_VOL, P_HI, P_LO, P_DRIVE, P_K_R7, P_K_C1, P_K_C6, P_K_C5, P_K_R4, P_K_R8, P_K_R11, P_K_VH };
#define NET_N 13
#define NET_M 5
#define NET_P 4
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 4
#define CMASK { { 3, 0, 0, 0 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CJ, CF, CF, CJ }
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 3
#define CMASK { { 3, 0, 0 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CF, CF }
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
    int ver = 0;
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_R7], 1.0f, 100.0f, 1.0f, &r[M_R7]);
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C6], 0.5f, 220.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C5], 10.0f, 2000.0f, 1e-06f, &r[M_C5]);
    popt(p[P_K_R4], 100.0f, 10000.0f, 0.001f, &r[M_R4]);
    popt(p[P_K_R8], 10.0f, 330.0f, 1.0f, &r[M_R8]);
    popt(p[P_K_R11], 10.0f, 330.0f, 1.0f, &r[M_R11]);
    popt(p[P_K_VH], 15.0f, 60.0f, 1.0f, &r[M_VH]);
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VP = r[M_VH];
    const float v_VM = r[M_VH] / 2.0f;

    /* 1: buffer and gain op-amp | nodes 1 IN 2 a 3 n 4 f 5 b 6 i 7 o 8 VM 9 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_rail(8, v_VM, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 8, r[M_R2]);
    net_opamp(3, 4, 4);
    net_cap(4, 5, r[M_C4]);
    net_res(5, 6, r[M_R4]);
    net_res(6, 7, pot(((r[M_PD] * k_alog(p[P_DRIVE])) + 0.05f)));
    net_cap(6, 7, r[M_C5]);
    net_rail(9, r[M_VH] / 2.0f, 1e-6f);
    net_opsat(8, 6, 7, 9, ((r[M_VH] / 2.0f) - 1.5f));
    net_finish(&S.s[0], 0, 7, 1.0f, full, 0);

    /* 2: first half of the tube | nodes 1 IN 2 p 3 g 4 f 5 m 6 a 7 q 8 g2 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, r[M_VH] / 2.0f);
    net_cap(1, 2, r[M_C6]);
    net_res(2, 3, r[M_R6]);
    net_res(3, 0, r[M_R7]);
    net_dio(CJ, 3, 0, 0.003f, 8.0f);
    net_opamp(3, 4, 4);
    net_res(4, 5, 21.8f);
    net_res(6, 5, 1008.0f);
    net_res(5, 0, 18.8f);
    net_fet(1, 6, 5, 0, r[M_TB], r[M_TV]);
    net_rail(6, v_VP, r[M_R8]);
    net_cap(6, 7, r[M_C7]);
    net_res(7, 8, r[M_R9]);
    net_res(8, 0, r[M_R10]);
    net_dio(CJ, 8, 0, 0.003f, 8.0f);
    net_finish(&S.s[1], 4, 6, 1.0f, full, 0);

    /* 3: second half of the tube, tone controls, Level | nodes 1 IN 2 p 3 g 4 f 5 m 6 a 7 h 8 t 9 j 10 n 11 k 12 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 12);
    net_in(1, 1.0f, r[M_VH] * 0.6f);
    net_cap(1, 2, r[M_C7]);
    net_res(2, 3, r[M_R9]);
    net_res(3, 0, r[M_R10]);
    net_dio(CJ, 3, 0, 0.003f, 8.0f);
    net_opamp(3, 4, 4);
    net_res(4, 5, 21.8f);
    net_res(6, 5, 1008.0f);
    net_res(5, 0, 18.8f);
    net_fet(1, 6, 5, 0, r[M_TB], r[M_TV]);
    net_rail(6, v_VP, r[M_R11]);
    net_cap(6, 7, r[M_C8]);
    net_res(7, 8, pot(((r[M_PH] * (1.0f - k_lin(p[P_HI]))) + 0.05f)));
    net_res(8, 9, pot(((r[M_PH] * k_lin(p[P_HI])) + 0.05f)));
    net_res(8, 9, r[M_R14]);
    net_res(6, 10, r[M_R12]);
    net_cap(10, 9, r[M_C9]);
    net_cap(10, 11, r[M_C10]);
    net_res(9, 11, pot(((r[M_PL] * k_lin(p[P_LO])) + 0.05f)));
    net_cap(11, 0, r[M_C11]);
    net_res(11, 0, r[M_R16]);
    net_res(8, 12, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(12, 0, pot(((r[M_PV] * k_alog(p[P_VOL])) + 0.001f)));
    net_finish(&S.s[2], 3, 12, 0.8f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton0, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 0, 1, 1 },
                         (const uint32_t[]){ 1, 3, 7 }, 1u, 7u, 7u, 1u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 4, newton1, (const uint32_t[]){ 1, 3, 3, 3 },
                         (const uint32_t[]){ 1, 15 },
                         (const uint32_t[]){ 1, 3 }, 15u, 3u, 3u, 15u, 1, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 3, newton2, (const uint32_t[]){ 1, 31, 31 },
                         (const uint32_t[]){ 1, 7, 7, 7, 7 },
                         (const uint32_t[]){ 1, 3, 5, 9, 17 }, 7u, 31u, 31u, 7u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}
