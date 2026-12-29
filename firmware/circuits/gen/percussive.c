/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Percussive: written by firmware/circuits/kit.py from specs/percussive.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_PH, M_PV, M_H1, M_LK, M_H2, M_N };
static const float parts[N_VER][M_N] = {
    { /* Stock */ 220.0f, 20.0f, 750.0f, 91.0f, 4.7f, 0.0001f, 0.047f, 47.0f, 1.0f, 0.001f, 0.1f, 100.0f, 50.0f, 40.0f, 0.05f, 200.0f },
    { /* Biting */ 51.0f, 91.0f, 3900.0f, 91.0f, 4.7f, 0.0001f, 0.047f, 47.0f, 2.2f, 0.0015f, 0.1f, 100.0f, 50.0f, 40.0f, 0.05f, 200.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_BAL, P_HARM, P_VERSION, P_K_C2, P_K_R1, P_K_R2, P_K_R3, P_K_R4, P_K_R5, P_K_C5, P_K_H1, P_K_H2, P_SUPPLY };
#define NET_N 10
#define NET_M 6
#define NET_P 6
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_CALL static
#ifndef CLOOSE
#define CLOOSE 1.5f
#endif                                               /* a costly circuit: samples that need many iterations may stop earlier */
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 6
#define CMASK { { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[1]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 6, OS_LOG2 };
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
    popt(p[P_K_C2], 1.0f, 470.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_R1], 20.0f, 1000.0f, 1.0f, &r[M_R1]);
    popt(p[P_K_R2], 5.0f, 220.0f, 1.0f, &r[M_R2]);
    popt(p[P_K_R3], 100.0f, 5000.0f, 1.0f, &r[M_R3]);
    popt(p[P_K_R4], 10.0f, 470.0f, 1.0f, &r[M_R4]);
    popt(p[P_K_R5], 0.1f, 47.0f, 1.0f, &r[M_R5]);
    popt(p[P_K_C5], 0.1f, 47.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_H1], 15.0f, 250.0f, 1.0f, &r[M_H1]);
    popt(p[P_K_H2], 50.0f, 600.0f, 1.0f, &r[M_H2]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: the whole pedal | nodes 1 IN 2 a 3 b 4 k 5 e 6 c 7 b2 8 d 9 q 10 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, pot((r[M_PH] * (1.0f - k_alog(p[P_HARM])))));
    net_res(2, 0, pot((r[M_PH] * k_alog(p[P_HARM]))));
    net_cap(2, 0, r[M_C1]);
    net_cap(2, 3, r[M_C2]);
    net_res(3, 4, r[M_R1]);
    net_bjta(-1, 4, 3, 5, 0.0055f, r[M_H1]);
    net_res(4, 0, r[M_R2]);
    net_cap(5, 0, r[M_C3]);
    net_bjta(1, 6, 7, 5, 2e-11f, r[M_H2]);
    net_rail(6, va, r[M_R4]);
    net_res(6, 7, r[M_R3]);
    net_cap(7, 4, r[M_C4]);
    net_cap(4, 0, r[M_C5]);
    net_cap(6, 8, r[M_C6]);
    net_dio(CJ, 0, 8, 0.0002f, 1.3f);
    net_res(8, 9, r[M_R5]);
    net_dio(CJ, 9, 0, 0.0002f, 1.3f);
    net_res(8, 10, pot((r[M_PV] * (1.0f - k_alog(p[P_BAL])))));
    net_res(10, 0, pot((r[M_PV] * k_alog(p[P_BAL]))));
    net_bjtc(-1, 4, 3, 5, 0.0055f, (r[M_H1] + 1.0f) * 0.0055f / k_max(r[M_LK] - 0.0055f, 0.000275f));
    net_bjtc(1, 6, 7, 5, 2e-11f, 5.0f);
    net_finish(&S.s[0], 5, 10, 4.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 6, newton0, (const uint32_t[]){ 63, 63, 59, 59, 59, 59 },
                         (const uint32_t[]){ 63, 63, 51, 63, 63, 63 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32 }, 63u, 59u, 59u, 63u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
