/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Round Drive: written by firmware/circuits/kit.py from specs/round_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R4, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R28, M_R29, M_R30, M_R31, M_R32, M_R33, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_C19, M_C20, M_C21, M_PD, M_PT, M_PV, M_NA, M_NB, M_JB, M_JV, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 1000.0f, 100.0f, 10.0f, 3.3f, 10.0f, 220.0f, 220.0f, 2.7f, 6.8f, 0.47f, 3.3f, 2.7f, 100.0f, 33.0f, 10.0f, 1.0f, 2.2f, 4.7f, 47.0f, 150.0f, 1.0f, 6.8f, 12.0f, 4.7f, 12.0f, 4.7f, 100.0f, 10.0f, 100.0f, 1.0f, 0.047f, 0.018f, 1.0f, 0.01f, 0.056f, 1.0f, 0.47f, 4.7e-05f, 0.056f, 0.0012f, 0.47f, 10.0f, 0.012f, 1.0f, 10.0f, 0.0068f, 0.018f, 0.033f, 0.022f, 1.0f, 1.0f, 100.0f, 10.0f, 100.0f, 1.0f, 1.0f, 14.0f, -0.53f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_VOL, P_TONE, P_DRIVE, P_K_NA, P_K_NB, P_K_C2, P_K_R13, P_K_C7, P_K_C5, P_K_C9, P_K_C13, P_K_C16, P_SUPPLY };
#define NET_N 13
#define NET_M 5
#define NET_P 5
#define NET_S 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 5
#define CMASK { { 3, 3, 3, 3, 3 }, { 3, 3, 2, 2, 2 }, { 0, 3, 3, 2, 3 }, { 0, 0, 3, 3, 3 }, { 0, 3, 3, 3, 3 } }
#define CTYPE { CF, CF, CJ, CA, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CF, CF, CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton3
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[6]; int ver; } S;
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
    popt(p[P_K_C2], 1.0f, 1000.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_R13], 100.0f, 10000.0f, 0.001f, &r[M_R13]);
    popt(p[P_K_C7], 10.0f, 2200.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C5], 1.0f, 470.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C9], 1.0f, 470.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C13], 1.0f, 100.0f, 0.001f, &r[M_C13]);
    popt(p[P_K_C16], 0.5f, 100.0f, 0.001f, &r[M_C16]);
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

    /* 1: buffers, input filter | nodes 1 IN 2 a 3 b 4 c 5 d 6 e 7 f 8 n 9 k 10 g 11 h */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 11);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R1]);
    net_short(2, 3, r[M_C1]);
    net_rail(3, v_VB, r[M_R2]);
    net_opamp(3, 4, 4);
    net_cap(4, 5, r[M_C2]);
    net_rail(5, v_VB, r[M_R4]);
    net_opamp(5, 6, 6);
    net_cap(6, 7, r[M_C3]);
    net_cap(7, 8, r[M_C4]);
    net_res(7, 9, r[M_R6]);
    net_res(8, 9, r[M_R8]);
    net_res(9, 10, r[M_R7]);
    net_cap(10, 0, r[M_C5]);
    net_dio(CA, 8, 11, 2.52e-06f, 1.752f);
    net_cap(11, 0, r[M_C6]);
    net_rail(8, va, r[M_R9]);
    net_res(8, 0, r[M_R10]);
    net_finish(&S.s[0], 1, 8, 1.0f, full, 0);

    /* 2: discrete op-amp with diodes | nodes 1 IN 2 VA 3 m 4 s 5 d 6 o 7 g */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, v_VB);
    net_rail(2, va, 1e-6f);
    net_jsat(2, 3, 4, r[M_JB], r[M_JV]);
    net_jsat(5, 1, 4, r[M_JB], r[M_JV]);
    net_res(4, 0, r[M_R12]);
    net_res(2, 5, r[M_R11]);
    net_bjta(-1, 6, 5, 2, 2e-11f, 200.0f);
    net_res(6, 0, r[M_R15]);
    net_cap(3, 6, r[M_C8]);
    net_cap(3, 7, r[M_C7]);
    net_res(7, 0, r[M_R13]);
    net_res(3, 6, pot((r[M_R14] + (r[M_PD] * k_alog(p[P_DRIVE])))));
    net_dio(CA, 3, 6, d_NA[0], d_NA[1]);
    net_bjtc(-1, 6, 5, 2, 2e-11f, 5.0f);
    const float g1[] = { -0.34f, -0.4f, 0.6f, 0.0f, (0.6f - (va / 2.0f)) };
    net_finish(&S.s[1], 4, 6, 1.0f, full, g1);

    /* 3: JFET stage | nodes 1 IN 2 a 3 g 4 d 5 s 6 h 7 f 8 x */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C9]);
    net_res(2, 3, r[M_R16]);
    net_res(3, 0, r[M_R17]);
    net_cap(3, 0, r[M_C10]);
    net_fet(1, 4, 3, 5, r[M_JB], r[M_JV]);
    net_rail(4, va, r[M_R18]);
    net_res(5, 0, r[M_R20]);
    net_res(5, 6, r[M_R19]);
    net_cap(6, 0, r[M_C12]);
    net_cap(4, 7, r[M_C11]);
    net_dio(CA, 3, 7, d_NB[0], d_NB[1]);
    net_res(4, 8, r[M_R21]);
    net_cap(8, 0, r[M_C13]);
    net_finish(&S.s[2], 3, 8, 1.0f, full, 0);

    /* 4: recovery | nodes 1 IN 2 a 3 p 4 m 5 o 6 VB 7 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, va * 0.6f);
    net_rail(6, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C14]);
    net_res(2, 3, r[M_R22]);
    net_res(3, 6, r[M_R23]);
    net_res(4, 7, r[M_R24]);
    net_cap(7, 0, r[M_C15]);
    net_res(4, 5, r[M_R25]);
    net_opsat(3, 4, 5, 6, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[3], 0, 5, 1.0f, full, 0);

    /* 5: fixed equaliser | nodes 1 IN 2 m 3 a 4 VB 5 o 6 b */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_res(1, 2, r[M_R26]);
    net_cap(1, 3, r[M_C16]);
    net_res(3, 2, r[M_R27]);
    net_res(2, 5, r[M_R28]);
    net_res(2, 6, r[M_R29]);
    net_cap(6, 5, r[M_C17]);
    net_opsat(4, 2, 5, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[4], 0, 5, 1.0f, full, 0);

    /* 6: tone, level, buffer | nodes 1 IN 2 a 3 w 4 b 5 v 6 g 7 e 8 h 9 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C18]);
    net_res(2, 3, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(3, 4, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_cap(4, 0, r[M_C19]);
    net_res(3, 5, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(5, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_short(5, 6, r[M_C20]);
    net_rail(6, v_VB, r[M_R30]);
    net_opamp(6, 7, 7);
    net_res(7, 0, r[M_R31]);
    net_short(7, 8, r[M_C21]);
    net_res(8, 0, r[M_R32]);
    net_res(8, 9, r[M_R33]);
    net_finish(&S.s[5], 0, 9, 0.55f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 1, newton0, (const uint32_t[]){ 31 },
                         (const uint32_t[]){ 0, 1, 1, 1, 1 },
                         (const uint32_t[]){ 1, 3, 5, 9, 16 }, 1u, 15u, 15u, 1u, 1, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 5, newton1, (const uint32_t[]){ 3, 0, 0, 3, 3 },
                         (const uint32_t[]){ 28, 28 },
                         (const uint32_t[]){ 1, 2 }, 2u, 0u, 3u, 28u, 0, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 3, newton2, (const uint32_t[]){ 7, 19, 27 },
                         (const uint32_t[]){ 4, 4, 3, 4, 7 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 7u, 3u, 16u, 7u, 0, 0);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton3, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 0, 1 },
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 1);
}

static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton3, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 1);
}

static __attribute__((noinline)) void run5(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0, 0 },
                         (const uint32_t[]){ 1, 2 }, 0u, 3u, 3u, 0u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
    run3(&S.s[3], x, n);
    run4(&S.s[4], x, n);
    run5(&S.s[5], x, n);
}
