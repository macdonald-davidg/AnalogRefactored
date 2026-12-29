/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Glam Fuzz: written by firmware/circuits/kit.py from specs/glam_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 4
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_PS, M_PT, M_PV, M_ND, M_H, M_RL, M_N };
static const float parts[N_VER][M_N] = {
    { /* 1976 */ 39.0f, 100.0f, 470.0f, 0.1f, 15.0f, 1.0f, 10.0f, 100.0f, 470.0f, 0.1f, 10.0f, 10.0f, 100.0f, 470.0f, 15.0f, 0.1f, 39.0f, 39.0f, 0.1f, 0.00047f, 0.1f, 0.1f, 0.00047f, 0.1f, 0.00047f, 0.1f, 0.1f, 0.0033f, 0.0015f, 0.01f, 100.0f, 100.0f, 100.0f, 1.0f, 220.0f, 1000.0f },
    { /* Second */ 33.0f, 100.0f, 470.0f, 0.1f, 15.0f, 1.0f, 8.2f, 100.0f, 470.0f, 0.1f, 10.0f, 8.2f, 100.0f, 470.0f, 15.0f, 0.1f, 33.0f, 33.0f, 0.1f, 0.00047f, 0.1f, 0.1f, 0.00047f, 0.1f, 0.00047f, 0.1f, 0.1f, 0.0033f, 0.0015f, 0.01f, 100.0f, 100.0f, 100.0f, 1.0f, 220.0f, 1000.0f },
    { /* Third */ 39.0f, 100.0f, 470.0f, 0.1f, 10.0f, 1.0f, 10.0f, 100.0f, 470.0f, 0.1f, 10.0f, 10.0f, 100.0f, 470.0f, 15.0f, 0.1f, 39.0f, 39.0f, 0.1f, 0.00047f, 0.1f, 0.1f, 0.00047f, 0.1f, 0.00047f, 0.1f, 0.1f, 0.0033f, 0.0f, 0.01f, 100.0f, 100.0f, 100.0f, 1.0f, 220.0f, 1000.0f },
    { /* Bass */ 39.0f, 100.0f, 470.0f, 0.1f, 15.0f, 1.0f, 10.0f, 100.0f, 470.0f, 0.1f, 10.0f, 10.0f, 100.0f, 470.0f, 15.0f, 0.1f, 39.0f, 39.0f, 0.22f, 0.001f, 0.22f, 0.22f, 0.001f, 0.22f, 0.001f, 0.22f, 0.22f, 0.0033f, 0.0015f, 0.01f, 100.0f, 100.0f, 100.0f, 1.0f, 220.0f, 1000.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 15
enum { P_VOL, P_TONE, P_FUZZ, P_VERSION, P_K_ND, P_K_C1, P_K_C3, P_K_C8, P_K_C2, P_K_R5, P_K_R11, P_K_C12, P_K_C10, P_K_H, P_SUPPLY };
#define NET_N 21
#define NET_M 11
#define NET_P 7
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 7
#define CMASK { { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CA, CJ, CJ, CJ }
#define CIDLE 3
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[1]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 11, OS_LOG2 };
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
    popt(p[P_K_C1], 1.0f, 1000.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C3], 1.0f, 1000.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C3], 1.0f, 1000.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C3], 1.0f, 1000.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C8], 1.0f, 1000.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C5]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C7]);
    popt(p[P_K_R5], 2.0f, 47.0f, 1.0f, &r[M_R5]);
    popt(p[P_K_R11], 10.0f, 2000.0f, 0.001f, &r[M_R11]);
    popt(p[P_K_R11], 10.0f, 2000.0f, 0.001f, &r[M_R17]);
    popt(p[P_K_C12], 1.0f, 220.0f, 0.001f, &r[M_C12]);
    popt(p[P_K_C10], 0.5f, 100.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_H], 50.0f, 900.0f, 1.0f, &r[M_H]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: the whole circuit | nodes 1 IN 2 sa 3 sb 4 sc 5 se 6 st 7 sw 8 ua 9 ub 10 uc 11 ue 12 va 13 vb 14 vc 15 ve 16 vh 17 vt 18 vq 19 vl 20 vx 21 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 21);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R1]);
    net_res(3, 0, r[M_R2]);
    net_res(4, 3, r[M_R3]);
    net_cap(4, 3, r[M_C2]);
    net_rail(4, va, r[M_R5]);
    net_res(5, 0, r[M_R4]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_cap(4, 6, r[M_C3]);
    net_res(6, 7, pot((r[M_PS] * (1.0f - k_alog(p[P_FUZZ])))));
    net_res(7, 0, pot(((r[M_PS] * k_alog(p[P_FUZZ])) + r[M_R7])));
    net_cap(7, 8, r[M_C4]);
    net_res(8, 9, r[M_R8]);
    net_res(9, 0, r[M_R9]);
    net_res(10, 9, r[M_R10]);
    net_cap(10, 9, r[M_C5]);
    net_rail(10, va, r[M_R12]);
    net_res(11, 0, r[M_R11]);
    net_bjta(1, 10, 9, 11, 2e-11f, r[M_H]);
    net_cap(10, 12, r[M_C6]);
    net_res(12, 13, r[M_R13]);
    net_res(13, 0, r[M_R14]);
    net_res(14, 13, r[M_R15]);
    net_cap(14, 13, r[M_C7]);
    net_rail(14, va, r[M_R16]);
    net_res(15, 0, r[M_R17]);
    net_bjta(1, 14, 13, 15, 2e-11f, r[M_H]);
    net_cap(13, 16, r[M_C8]);
    net_dio(CA, 16, 14, d_ND[0], d_ND[1]);
    net_cap(14, 17, r[M_C9]);
    net_cap(17, 18, r[M_C10] + r[M_C11]);
    net_res(18, 0, r[M_R18]);
    net_res(17, 19, r[M_R19]);
    net_cap(19, 0, r[M_C12]);
    net_res(18, 20, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(20, 19, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_res(20, 21, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(21, 0, pot(k_par((r[M_PV] * k_alog(p[P_VOL])), r[M_RL])));
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_bjtc(1, 10, 9, 11, 2e-11f, 5.0f);
    net_bjtc(1, 14, 13, 15, 2e-11f, 5.0f);
    net_finish(&S.s[0], 4, 21, 6.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 11, 7, newton0, (const uint32_t[]){ 1919, 1919, 1919, 2047, 1919, 1919, 1919 },
                         (const uint32_t[]){ 127, 127, 127, 127, 127, 127, 127, 8, 127, 127, 127 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024 }, 127u, 1919u, 1919u, 127u, 1, 3);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
