/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Heavy Dist: written by firmware/circuits/kit.py from specs/heavy_dist.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R28, M_R29, M_R30, M_R33, M_R34, M_R35, M_R36, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_C19, M_C20, M_C21, M_C22, M_PD, M_PL, M_PH, M_PV, M_NU, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 1000.0f, 22.0f, 100.0f, 470.0f, 10.0f, 0.022f, 0.15f, 22.0f, 100.0f, 470.0f, 0.12f, 1.0f, 10.0f, 68.0f, 220.0f, 47.0f, 10.0f, 10.0f, 68.0f, 3.3f, 3.3f, 10.0f, 100.0f, 0.33f, 82.0f, 0.33f, 100.0f, 0.33f, 470.0f, 10.0f, 1.0f, 100.0f, 0.047f, 0.047f, 0.0001f, 47.0f, 10.0f, 0.047f, 0.0001f, 0.0001f, 0.047f, 1.0f, 0.001f, 1.0f, 0.00047f, 10.0f, 1.5f, 0.068f, 0.15f, 0.0068f, 0.1f, 0.0047f, 0.047f, 1.0f, 250.0f, 10.0f, 10.0f, 10.0f, 1.0f, 6.0f },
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
enum { P_VOL, P_LOW, P_HIGH, P_DIST, P_K_NU, P_K_ND, P_K_C2, P_K_C9, P_K_C17, P_K_C19, P_SUPPLY };
#define NET_N 21
#define NET_M 7
#define NET_P 4
#define NET_S 2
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
#define CTYPE { CJ, CJ, CJ, CJ }
#define CIDLE 2
#define CMID 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CA, CJ, CJ }
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[5]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 7, OS_LOG2 };
static void design(const float *p, int full);
static void run(float *x, int n);
#define PEDAL_LOW
static void run_low(float *x, int n);
#include "../../effects/sdk/pedal.h"

#pragma GCC push_options
#pragma GCC optimize("Os")
static void design(const float *p, int full)
{
    float r[M_N], va = 9.0f;
    int ver = 0;
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C2], 1.0f, 470.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C9], 1.0f, 470.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C17], 10.0f, 1000.0f, 0.001f, &r[M_C17]);
    popt(p[P_K_C19], 10.0f, 1000.0f, 0.001f, &r[M_C19]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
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

    /* 1: input and two transistor stages | nodes 1 IN 2 a 3 f 4 g 5 b 6 c 7 s 8 e 9 h 10 j 11 k 12 b3 13 c3 14 e3 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 14);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_rail(2, v_VB, r[M_R1] + r[M_R2]);
    net_opamp(2, 3, 3);
    net_cap(3, 4, r[M_C2]);
    net_res(4, 5, r[M_R4]);
    net_res(5, 0, r[M_R5]);
    net_res(5, 6, r[M_R6]);
    net_cap(5, 6, r[M_C3]);
    net_res(7, 6, r[M_R7]);
    net_res(8, 0, r[M_R8]);
    net_rail(7, va, r[M_R14]);
    net_cap(7, 0, r[M_C4]);
    net_res(6, 9, r[M_R9]);
    net_cap(9, 10, r[M_C5]);
    net_res(10, 0, pot((r[M_PD] * k_lin(p[P_DIST]))));
    net_cap(6, 11, r[M_C6]);
    net_res(11, 12, r[M_R10]);
    net_res(7, 12, r[M_R11]);
    net_res(12, 13, r[M_R12]);
    net_cap(12, 13, r[M_C7]);
    net_res(7, 14, r[M_R13]);
    net_res(13, 0, r[M_R15]);
    net_rail(13, va, r[M_R16]);
    net_bjta(1, 6, 5, 8, 2e-11f, 400.0f);
    net_bjta(-1, 13, 12, 14, 2e-11f, 300.0f);
    net_bjtc(-1, 13, 12, 14, 2e-11f, 5.0f);
    net_bjtc(1, 6, 5, 8, 2e-11f, 5.0f);
    net_finish(&S.s[0], 2, 13, 1.0f, full, 0);

    /* 2: asymmetric clipping stage | nodes 1 IN 2 m 3 o 4 VB 5 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, va * 0.444f);
    net_rail(4, v_VB, 1e-6f);
    net_opsat(1, 2, 3, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_res(2, 3, r[M_R17]);
    net_cap(2, 3, r[M_C8]);
    net_dio(CJ, 2, 3, d_NU[0], d_NU[1]);
    net_dio(CJ, 3, 2, d_ND[0], d_ND[1]);
    net_cap(2, 5, r[M_C9]);
    net_res(5, 0, pot((r[M_R18] + (r[M_PD] * (1.0f - k_lin(p[P_DIST]))))));
    net_finish(&S.s[1], 3, 3, 1.0f, full, 0);

    /* 3: germanium pair in series, second clipper | nodes 1 IN 2 a 3 x 4 y 5 d 6 n */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C10]);
    net_res(2, 3, r[M_R19]);
    net_dio(CA, 3, 4, 0.0002f, 1.3f);
    net_res(4, 5, r[M_R20]);
    net_dio(CA, 5, 0, 2.52e-06f, 1.752f);
    net_cap(5, 0, r[M_C11]);
    net_cap(5, 6, r[M_C12]);
    net_rail(6, v_VB, r[M_R21]);
    net_finish(&S.s[2], 2, 6, 1.0f, full, 0);

    /* 4: gyrator filters | nodes 1 IN 2 f 3 a 4 b 5 o 6 wl 7 g1 8 h1 9 k1 10 wh 11 g2 12 h2 13 k2 14 g3 15 h3 16 k3 */
    net_begin(2.0 * 44.1, 16);
    net_in(1, 1.0f, v_VB);
    net_opamp(1, 2, 2);
    net_res(2, 3, r[M_R22]);
    net_opamp(3, 4, 5);
    net_res(4, 5, r[M_R23]);
    net_cap(4, 5, r[M_C13]);
    net_res(3, 6, pot((r[M_PL] * k_lin(p[P_LOW]))));
    net_res(6, 4, pot((r[M_PL] * (1.0f - k_lin(p[P_LOW])))));
    net_cap(6, 7, r[M_C15]);
    net_cap(7, 8, r[M_C16]);
    net_rail(8, v_VB, r[M_R25]);
    net_opamp(8, 9, 9);
    net_res(9, 7, r[M_R26]);
    net_res(3, 10, pot((r[M_PH] * k_lin(p[P_HIGH]))));
    net_res(10, 4, pot((r[M_PH] * (1.0f - k_lin(p[P_HIGH])))));
    net_cap(10, 11, r[M_C17]);
    net_cap(11, 12, r[M_C18]);
    net_rail(12, v_VB, r[M_R27]);
    net_opamp(12, 13, 13);
    net_res(13, 11, r[M_R28]);
    net_cap(10, 14, r[M_C19]);
    net_cap(14, 15, r[M_C20]);
    net_rail(15, v_VB, r[M_R29]);
    net_opamp(15, 16, 16);
    net_res(16, 14, r[M_R30]);
    net_finish(&S.s[3], 0, 5, 1.0f, full, 0);

    /* 5: level, output buffer | nodes 1 IN 2 a 3 b 4 w 5 g 6 e 7 f 8 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, v_VB);
    net_short(1, 2, r[M_C14]);
    net_res(2, 3, r[M_R24]);
    net_res(3, 4, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(4, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_cap(4, 5, r[M_C21]);
    net_rail(5, v_VB, r[M_R33]);
    net_opamp(5, 6, 6);
    net_res(6, 0, r[M_R34]);
    net_res(6, 7, r[M_R35]);
    net_short(7, 8, r[M_C22]);
    net_res(8, 0, r[M_R36]);
    net_finish(&S.s[4], 0, 8, 6.5f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 4, newton0, (const uint32_t[]){ 127, 127, 127, 127 },
                         (const uint32_t[]){ 0, 15, 15, 15, 15, 15, 15 },
                         (const uint32_t[]){ 1, 3, 5, 9, 17, 33, 65 }, 15u, 127u, 127u, 15u, 1, 2);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 3, newton1, (const uint32_t[]){ 3, 3, 3 },
                         (const uint32_t[]){ 7, 1 },
                         (const uint32_t[]){ 3, 2 }, 7u, 3u, 3u, 7u, 1, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 2, newton2, (const uint32_t[]){ 7, 6 },
                         (const uint32_t[]){ 1, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4 }, 1u, 0u, 6u, 3u, 0, 0);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0, 0, 0, 0, 0, 0, 0 },
                         (const uint32_t[]){ 127, 126, 126, 126, 126, 126, 126 }, 0u, 127u, 127u, 0u, 1, 0);
}

static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 1, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}

static void run_low(float *x, int n)
{
    run3(&S.s[3], x, n);
    for (int i = 0; i < n; i++)
        x[i] = clampf(x[i], -3.17f, 3.17f);
    run4(&S.s[4], x, n);
}
