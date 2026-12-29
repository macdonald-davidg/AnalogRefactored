/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Contour: written by firmware/circuits/kit.py from specs/contour.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_PG, M_PT, M_PB, M_PC, M_PV, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 3.3f, 9.1f, 680.0f, 10.0f, 6.8f, 1.0f, 47.0f, 220.0f, 0.1f, 33.0f, 33.0f, 100.0f, 100.0f, 1000.0f, 0.01f, 0.0001f, 0.047f, 0.068f, 4.7e-05f, 0.1f, 0.022f, 0.22f, 0.022f, 0.22f, 0.0022f, 0.1f, 0.047f, 0.001f, 0.22f, 0.001f, 0.22f, 100.0f, 25.0f, 100.0f, 100.0f, 100.0f, 1.0f },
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
enum { P_GAIN, P_BASS, P_CONT, P_TREBLE, P_VOL, P_K_ND, P_K_C1, P_K_C3, P_K_C4, P_K_C5, P_K_C7, P_K_C9, P_K_C16, P_SUPPLY };
#define NET_N 14
#define NET_M 6
#define NET_P 2
#define NET_S 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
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
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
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
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C3], 1.0f, 1000.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C4], 1.0f, 1000.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C5], 10.0f, 3000.0f, 1e-06f, &r[M_C5]);
    popt(p[P_K_C7], 1.0f, 220.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C9], 1.0f, 470.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C16], 50.0f, 5000.0f, 1e-06f, &r[M_C16]);
    popt(p[P_SUPPLY], 6.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: first stage | nodes 1 IN 2 p 3 m 4 o 5 MID 6 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_rail(2, v_VB, r[M_R1]);
    net_cap(3, 4, r[M_C2]);
    net_res(3, 4, pot((r[M_PG] * k_lin(p[P_GAIN]))));
    net_res(3, 6, r[M_R2]);
    net_cap(6, 0, r[M_C3]);
    net_rail(5, va / 2.0f, 1e-6f);
    net_opsat(2, 3, 4, 5, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[0], 0, 4, 1.0f, full, 0);

    /* 2: second stage | nodes 1 IN 2 a 3 b 4 m 5 VB 6 o 7 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, v_VB);
    net_rail(5, v_VB, 1e-6f);
    net_res(1, 2, pot((r[M_PG] * (1.0f - k_lin(p[P_GAIN])))));
    net_cap(2, 3, r[M_C4]);
    net_res(3, 4, r[M_R3]);
    net_res(4, 6, r[M_R4]);
    net_cap(4, 6, r[M_C5]);
    net_rail(7, va / 2.0f, 1e-6f);
    net_opsat(5, 4, 6, 7, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[1], 0, 6, 1.0f, full, 0);

    /* 3: diodes, bass and treble, recovery stage | nodes 1 IN 2 x 3 d 4 VB 5 t 6 b 7 p 8 s 9 u 10 m 11 o 12 MID 13 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 13);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C6]);
    net_res(2, 3, r[M_R5]);
    net_dio(CA, 3, 4, d_ND[0], d_ND[1]);
    net_cap(3, 5, r[M_C7]);
    net_res(3, 6, r[M_R6]);
    net_res(5, 7, pot((r[M_PT] * (1.0f - k_lin(p[P_TREBLE])))));
    net_res(7, 8, pot((r[M_PT] * k_lin(p[P_TREBLE]))));
    net_cap(6, 8, r[M_C8]);
    net_res(8, 9, pot((r[M_PB] * k_alog(p[P_BASS]))));
    net_cap(6, 9, r[M_C9]);
    net_res(9, 4, r[M_R7]);
    net_res(10, 11, r[M_R9]);
    net_cap(10, 11, r[M_C11]);
    net_res(10, 13, r[M_R8]);
    net_cap(13, 4, r[M_C10]);
    net_rail(12, va / 2.0f, 1e-6f);
    net_opsat(7, 10, 11, 12, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[2], 1, 11, 1.0f, full, 0);

    /* 4: Contour, output stage, volume | nodes 1 IN 2 a 3 b 4 c 5 k1 6 k2 7 d 8 m 9 VB 10 o 11 MID 12 w 13 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 13);
    net_in(1, 1.0f, v_VB);
    net_rail(9, v_VB, 1e-6f);
    net_res(1, 2, r[M_R10]);
    net_res(2, 3, r[M_R11]);
    net_res(3, 4, r[M_R12]);
    net_cap(2, 4, r[M_C14]);
    net_cap(2, 5, r[M_C12]);
    net_cap(3, 6, r[M_C13]);
    net_res(5, 9, pot((r[M_PC] * k_lin(p[P_CONT]))));
    net_res(6, 9, pot((r[M_PC] * (1.0f - k_lin(p[P_CONT])))));
    net_short(4, 7, r[M_C15]);
    net_res(7, 8, r[M_R13]);
    net_res(8, 10, r[M_R14]);
    net_cap(8, 10, r[M_C16]);
    net_res(10, 12, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(12, 9, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_short(12, 13, r[M_C17]);
    net_res(13, 0, r[M_R15]);
    net_rail(11, va / 2.0f, 1e-6f);
    net_opsat(9, 8, 10, 11, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[3], 0, 13, 3.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton0, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 0, 1, 1 },
                         (const uint32_t[]){ 1, 7, 5 }, 1u, 7u, 7u, 1u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton0, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 2, newton1, (const uint32_t[]){ 15, 63 },
                         (const uint32_t[]){ 1, 1, 1, 1, 3, 3 },
                         (const uint32_t[]){ 15, 15, 15, 15, 63, 47 }, 3u, 63u, 63u, 3u, 1, 1);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 1, newton0, (const uint32_t[]){ 15 },
                         (const uint32_t[]){ 1, 1, 1, 1 },
                         (const uint32_t[]){ 15, 15, 15, 15 }, 1u, 15u, 15u, 1u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
    run3(&S.s[3], x, n);
}
