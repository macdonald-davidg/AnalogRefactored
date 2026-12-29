/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* True Drive: written by firmware/circuits/kit.py from specs/true_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_C1, M_C2, M_C4, M_C6, M_C7, M_C8, M_C9, M_PG, M_PP, M_PL, M_N };
static const float parts[N_VER][M_N] = {
    { /* Open */ 1000.0f, 10.0f, 100.0f, 0.22f, 10.0f, 10.0f, 1.0f, 1.0f, 0.01f, 10.0f, 0.0f, 0.022f, 0.082f, 0.047f, 0.1f, 50.0f, 50.0f, 50.0f },
    { /* Modified */ 1000.0f, 10.0f, 100.0f, 2.2f, 10.0f, 10.0f, 1.0f, 1.0f, 0.01f, 0.1f, 0.00022f, 0.022f, 0.039f, 0.047f, 0.1f, 50.0f, 50.0f, 50.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_VOL, P_PRES, P_DRIVE, P_VERSION, P_MODE, P_XLF, P_K_C1, P_K_R4, P_K_C2, P_K_C4, P_K_C7, P_K_C6, P_SUPPLY };
#define NET_N 17
#define NET_M 6
#define NET_P 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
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
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_R4], 50.0f, 10000.0f, 0.001f, &r[M_R4]);
    popt(p[P_K_C2], 0.01f, 22.0f, 1.0f, &r[M_C2]);
    popt(p[P_K_C4], 10.0f, 2000.0f, 1e-06f, &r[M_C4]);
    popt(p[P_K_C7], 1.0f, 470.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C6], 1.0f, 220.0f, 0.001f, &r[M_C6]);
    popt(p[P_SUPPLY], 6.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va * 0.5495f;
    const float v_VX = ((va - 2.7f) * 0.6262f);
    const float l_mid = ((va / 2.0f) - k_ifgt(p[P_MODE], 0.5f, 0.3f, 0.0f));
    const float l_sw = (((va / 2.0f) - 1.5f) - k_ifgt(p[P_MODE], 0.5f, 0.3f, 0.0f));

    /* 1: the whole pedal | nodes 1 IN 2 a 3 b0 4 b1 5 p 6 m 7 o 8 MID 9 j 10 k 11 n 12 q 13 w 14 x 15 y 16 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 16);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(3, 2, r[M_R1]);
    net_res(4, 3, 0.001f);
    net_rail(4, v_VB, pot(k_ifgt(p[P_MODE], 0.5f, 1000000.0f, 0.001f)));
    net_rail(4, v_VX, pot(k_ifgt(p[P_MODE], 0.5f, 0.001f, 1000000.0f)));
    net_res(2, 5, r[M_R2]);
    net_rail(8, l_mid, 1e-6f);
    net_opsat(5, 6, 7, 8, l_sw);
    net_res(6, 9, r[M_R3]);
    net_cap(6, 9, r[M_C4]);
    net_res(7, 9, r[M_R5]);
    net_cap(6, 10, r[M_C2]);
    net_res(10, 0, pot((r[M_R4] + (r[M_PG] * k_alog((100.0f - p[P_DRIVE]))))));
    net_cap(9, 11, r[M_C7]);
    net_res(11, 0, r[M_R7]);
    net_res(7, 12, r[M_R6]);
    net_cap(12, 0, r[M_C6]);
    net_res(12, 13, pot((r[M_PP] * (1.0f - k_lin(p[P_PRES])))));
    net_res(13, 9, pot((r[M_PP] * k_lin(p[P_PRES]))));
    net_cap(13, 14, (r[M_C8] + k_ifgt(p[P_XLF], 0.5f, r[M_C9], 0.0f)));
    net_res(14, 15, pot((r[M_PL] * (1.0f - k_alog(p[P_VOL])))));
    net_res(15, 0, pot((r[M_PL] * k_alog(p[P_VOL]))));
    net_res(15, 16, r[M_R8]);
    net_res(16, 0, 1000.0f);
    net_finish(&S.s[0], 1, 16, 1.4f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 1, newton0, (const uint32_t[]){ 63 },
                         (const uint32_t[]){ 0, 1, 1, 1, 1, 1 },
                         (const uint32_t[]){ 1, 7, 5, 15, 63, 63 }, 1u, 63u, 63u, 1u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
