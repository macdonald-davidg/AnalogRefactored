/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Cream Drive: written by firmware/circuits/kit.py from specs/cream_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R26, M_R28, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_PG, M_PT, M_PM, M_PB, M_PV, M_NA, M_NB, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1.0f, 120.0f, 120.0f, 200.0f, 7.5f, 10.0f, 0.051f, 10000.0f, 1000.0f, 51.0f, 22.0f, 1.2f, 51.0f, 100.0f, 51.0f, 1.8f, 1.8f, 3.3f, 3.3f, 11.0f, 11.0f, 11.0f, 1000.0f, 10.0f, 0.1f, 4.7f, 0.001f, 22.0f, 0.01f, 0.00047f, 0.47f, 0.0047f, 0.22f, 0.00047f, 1.0f, 0.01f, 0.0047f, 0.022f, 0.01f, 1.0f, 0.0012f, 22.0f, 50.0f, 100.0f, 100.0f, 100.0f, 10.0f, 1.0f, 1.0f },
    { /* Bigger */ 1.0f, 120.0f, 120.0f, 200.0f, 7.5f, 10.0f, 0.051f, 10000.0f, 1000.0f, 150.0f, 0.002f, 0.47f, 15.0f, 47.0f, 39.0f, 1.8f, 1.8f, 3.3f, 3.3f, 11.0f, 11.0f, 11.0f, 1000.0f, 10.0f, 0.1f, 4.7f, 0.001f, 22.0f, 0.1f, 0.00047f, 1.0f, 0.0f, 0.47f, 0.00047f, 1.0f, 0.01f, 0.0033f, 0.022f, 0.01f, 1.0f, 0.00022f, 22.0f, 50.0f, 100.0f, 100.0f, 100.0f, 10.0f, 1.0f, 1.0f },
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
enum { P_GAIN, P_BASS, P_MID, P_TREBLE, P_VOL, P_VERSION, P_K_NA, P_K_NB, P_K_C5, P_K_R12, P_K_R17, P_K_C6, P_K_C10, P_SUPPLY };
#define NET_N 17
#define NET_M 7
#define NET_P 2
#define NET_S 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define COFFMAX 1
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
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
    int ver = pick(p[P_VERSION], N_VER);
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C5], 1.0f, 470.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_R12], 0.1f, 220.0f, 1.0f, &r[M_R12]);
    popt(p[P_K_R17], 0.1f, 220.0f, 1.0f, &r[M_R17]);
    popt(p[P_K_C6], 10.0f, 5000.0f, 1e-06f, &r[M_C6]);
    popt(p[P_K_C10], 10.0f, 5000.0f, 1e-06f, &r[M_C10]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    int n_NA = pick(p[P_K_NA], 8);
    const float *d_NA = dio[(n_NA ? n_NA : (int)r[M_NA]) - 1];
    int n_NB = pick(p[P_K_NB], 8);
    const float *d_NB = dio[(n_NB ? n_NB : (int)r[M_NB]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: buffer, first clipping stage | nodes 1 IN 2 p 3 m 4 o 5 MID 6 g2 7 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, ((r[M_C1] * r[M_C5]) / (r[M_C1] + r[M_C5])));
    net_rail(2, v_VB, r[M_R10]);
    net_cap(3, 6, r[M_C7]);
    net_res(6, 0, pot((r[M_R13] + (r[M_PG] * k_alog((100.0f - p[P_GAIN]))))));
    net_cap(6, 0, r[M_C8]);
    net_cap(3, 4, r[M_C6]);
    net_res(3, 4, r[M_R11]);
    net_dio(CA, 3, 7, d_NA[0], d_NA[1]);
    net_res(7, 4, r[M_R12]);
    net_rail(5, va / 2.0f, 1e-6f);
    net_opsat(2, 3, 4, 5, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[0], 1, 4, 1.0f, full, 0);

    /* 2: second clipping stage | nodes 1 IN 2 a 3 m 4 VB 5 o 6 MID 7 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C9]);
    net_res(2, 3, r[M_R14]);
    net_cap(3, 5, r[M_C10]);
    net_res(3, 5, r[M_R16]);
    net_dio(CA, 3, 7, d_NB[0], d_NB[1]);
    net_res(7, 5, r[M_R17]);
    net_rail(6, va / 2.0f, 1e-6f);
    net_opsat(4, 3, 5, 6, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[1], 1, 5, 1.0f, full, 0);

    /* 3: tone control and volume | nodes 1 IN 2 x 3 a 4 y 5 m 6 c 7 d 8 e 9 f 10 g 11 h 12 o 13 VB 14 MID 15 q 16 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 16);
    net_in(1, 1.0f, v_VB);
    net_rail(13, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C11]);
    net_res(2, 3, pot((r[M_R18] + (r[M_PT] * (1.0f - k_lin(p[P_TREBLE]))))));
    net_res(3, 4, pot((r[M_R19] + (r[M_PT] * k_lin(p[P_TREBLE])))));
    net_cap(3, 5, r[M_C12]);
    net_res(2, 6, r[M_R20]);
    net_res(6, 7, pot((r[M_PM] * (1.0f - k_lin(p[P_MID])))));
    net_res(7, 8, pot((r[M_PM] * k_lin(p[P_MID]))));
    net_res(8, 4, r[M_R21]);
    net_cap(6, 8, r[M_C13]);
    net_cap(7, 5, r[M_C14]);
    net_res(2, 9, r[M_R22]);
    net_res(9, 10, pot((r[M_PB] * (1.0f - k_lin(p[P_BASS])))));
    net_res(10, 11, pot((r[M_PB] * k_lin(p[P_BASS]))));
    net_res(11, 4, r[M_R23]);
    net_cap(9, 11, r[M_C15]);
    net_res(10, 5, r[M_R24]);
    net_cap(4, 12, r[M_C16]);
    net_cap(5, 12, r[M_C17]);
    net_res(5, 12, r[M_R26]);
    net_short(12, 15, r[M_C18]);
    net_res(15, 0, r[M_R28]);
    net_res(15, 16, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(16, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_rail(14, va / 2.0f, 1e-6f);
    net_opsat(13, 5, 12, 14, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[2], 0, 16, 2.6f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 2, newton0, (const uint32_t[]){ 15, 15 },
                         (const uint32_t[]){ 0, 2, 2, 3 },
                         (const uint32_t[]){ 1, 3, 5, 15 }, 3u, 15u, 15u, 3u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 2, newton0, (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 2, 3 },
                         (const uint32_t[]){ 1, 3 }, 3u, 3u, 3u, 3u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 1, newton1, (const uint32_t[]){ 127 },
                         (const uint32_t[]){ 1, 1, 1, 1, 1, 1, 1 },
                         (const uint32_t[]){ 127, 127, 127, 127, 127, 127, 127 }, 1u, 127u, 127u, 1u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}
