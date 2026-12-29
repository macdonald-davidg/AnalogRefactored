/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Sweet Drive: written by firmware/circuits/kit.py from specs/sweet_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 4
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R14, M_C1, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_PD, M_PN, M_PV, M_ND, M_NE, M_JB, M_JV, M_N };
static const float parts[N_VER][M_N] = {
    { /* First */ 360.0f, 15.0f, 3.0f, 1.0f, 1.0f, 27.0f, 10.0f, 147.0f, 1000.0f, 5.6f, 2.2f, 4.7f, 47.0f, 0.047f, 0.22f, 0.22f, 0.22f, 22.0f, 1.0f, 0.022f, 0.0047f, 0.022f, 0.0047f, 0.22f, 1.0f, 0.0047f, 0.0047f, 500.0f, 50.0f, 50.0f, 8.0f, 9.0f, 1.125f, -1.372f },
    { /* Second */ 360.0f, 15.0f, 3.0f, 1.0f, 1.0f, 27.0f, 10.0f, 147.0f, 1000.0f, 5.6f, 2.61f, 4.7f, 47.0f, 0.047f, 0.22f, 0.22f, 0.22f, 22.0f, 1.0f, 0.022f, 0.0047f, 0.022f, 0.022f, 0.22f, 1.0f, 0.0047f, 0.0047f, 500.0f, 50.0f, 50.0f, 8.0f, 9.0f, 1.125f, -1.372f },
    { /* Third */ 360.0f, 15.0f, 3.6f, 1.0f, 1.0f, 27.0f, 10.0f, 147.0f, 1000.0f, 5.6f, 2.6f, 4.7f, 47.0f, 0.047f, 0.22f, 0.22f, 0.22f, 22.0f, 1.0f, 0.022f, 0.0047f, 0.022f, 0.047f, 0.22f, 1.0f, 0.0047f, 0.0047f, 500.0f, 50.0f, 50.0f, 8.0f, 9.0f, 1.125f, -1.372f },
    { /* Bass */ 360.0f, 15.0f, 3.0f, 1.0f, 1.0f, 27.0f, 10.0f, 147.0f, 1000.0f, 5.6f, 2.2f, 2.0f, 27.0f, 0.022f, 0.22f, 0.22f, 0.22f, 22.0f, 1.0f, 0.022f, 0.0047f, 0.022f, 0.047f, 0.022f, 1.0f, 0.0f, 0.0022f, 500.0f, 50.0f, 50.0f, 3.0f, 9.0f, 1.125f, -1.372f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f }, { 1.4e-18f, 2.0f }, { 7e-06f, 1.8f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 15
enum { P_DRIVE, P_NATURE, P_VOL, P_VERSION, P_MODE, P_LOW, P_K_ND, P_K_NE, P_K_R4, P_K_C8, P_K_C11, P_K_R11, P_K_C12, P_K_C14, P_SUPPLY };
#define NET_N 14
#define NET_M 7
#define NET_P 3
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
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CA, CA, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CF, CF }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 7, OS_LOG2 };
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
    popt(p[P_K_R4], 0.1f, 22.0f, 1.0f, &r[M_R4]);
    popt(p[P_K_C8], 1.0f, 220.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_C11], 1.0f, 220.0f, 0.001f, &r[M_C11]);
    popt(p[P_K_R11], 0.5f, 22.0f, 1.0f, &r[M_R11]);
    popt(p[P_K_C12], 1.0f, 1000.0f, 0.001f, &r[M_C12]);
    popt(p[P_K_C14], 0.1f, 47.0f, 0.001f, &r[M_C14]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    int n_NE = pick(p[P_K_NE], 8);
    const float *d_NE = dio[(n_NE ? n_NE : (int)r[M_NE]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;
    const float l_cl = k_ifgt(p[P_LOW], 1.5f, (r[M_C5] + ((r[M_C3] * r[M_C4]) / (r[M_C3] + r[M_C4]))), k_ifgt(p[P_LOW], 0.5f, ((r[M_C3] * r[M_C4]) / (r[M_C3] + r[M_C4])), r[M_C3]));
    const float l_na = k_alog(p[P_NATURE]);

    /* 1: op-amp stage with both clippers | nodes 1 IN 2 a 3 p 4 m 5 o 6 MID 7 k 8 n 9 q 10 x 11 z 12 y 13 u */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 13);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_rail(2, v_VB, r[M_R1]);
    net_res(2, 3, r[M_R2]);
    net_dio(CA, 4, 5, d_ND[0], d_ND[1]);
    net_res(4, 5, pot((r[M_R3] + (r[M_PD] * k_alog(p[P_DRIVE])))));
    net_res(4, 7, r[M_R4]);
    net_cap(7, 0, l_cl);
    net_cap(7, 8, r[M_C6]);
    net_res(8, 0, pot(r[M_PN] * l_na));
    net_res(5, 9, r[M_R5]);
    net_cap(9, 10, r[M_C7]);
    net_dio(CA, 10, 0, d_NE[0], d_NE[1]);
    net_cap(10, 11, r[M_C8]);
    net_res(11, 4, r[M_R6]);
    net_res(10, 12, r[M_R7]);
    net_cap(12, 13, r[M_C9]);
    net_res(13, 4, r[M_R8]);
    net_cap(12, 0, r[M_C10]);
    net_rail(6, v_VB, 1e-6f);
    net_opsat(3, 4, 5, 6, ((va / 2.0f) - 0.1f));
    net_finish(&S.s[0], 2, 12, 1.0f, full, 0);

    /* 2: JFET stage and volume | nodes 1 IN 2 g 3 d 4 s 5 h 6 n 7 t 8 v 9 n2 10 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C11]);
    net_res(2, 0, r[M_R9]);
    net_fet(1, 3, 2, 4, r[M_JB], r[M_JV]);
    net_rail(3, va, r[M_R10]);
    net_res(4, 0, r[M_R11]);
    net_res(4, 5, pot((r[M_R12] + k_ifgt(p[P_MODE], 0.5f, 100000.0f, 0.0f))));
    net_cap(5, 6, r[M_C12]);
    net_res(6, 0, pot((r[M_PN] * (1.0f - l_na))));
    net_short(3, 7, r[M_C13]);
    net_res(7, 8, r[M_R14]);
    net_cap(7, 8, r[M_C14]);
    net_cap(8, 9, r[M_C15]);
    net_res(9, 0, pot(((r[M_PN] * (1.0f - l_na)) + k_ifgt(p[P_MODE], 0.5f, 0.0f, 100000.0f))));
    net_res(8, 10, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(10, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_finish(&S.s[1], 2, 10, 1.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 3, newton0, (const uint32_t[]){ 127, 127, 127 },
                         (const uint32_t[]){ 0, 4, 4, 7, 7, 7, 7 },
                         (const uint32_t[]){ 1, 3, 5, 127, 127, 127, 127 }, 7u, 127u, 127u, 7u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 2, newton1, (const uint32_t[]){ 3, 13 },
                         (const uint32_t[]){ 0, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 3u, 1u, 12u, 3u, 0, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
