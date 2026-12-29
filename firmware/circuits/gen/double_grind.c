/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Double Grind: written by firmware/circuits/kit.py from specs/double_grind.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R30, M_R31, M_R32, M_R35, M_R36, M_R37, M_R38, M_R39, M_R40, M_R41, M_R42, M_R43, M_R44, M_R45, M_R47, M_R48, M_C1, M_C2, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_C19, M_C20, M_C21, M_C22, M_C23, M_C24, M_C25, M_C26, M_C27, M_C28, M_C29, M_C30, M_C31, M_C32, M_C33, M_C34, M_PD, M_PM, M_PL, M_PB, M_PT, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 1000.0f, 10.0f, 100.0f, 220.0f, 220.0f, 2.2f, 2.2f, 100.0f, 100.0f, 47.0f, 300.0f, 3.3f, 8.06f, 150.0f, 10.0f, 10.0f, 10.0f, 47.0f, 47.0f, 47.0f, 10.0f, 47.0f, 22.0f, 47.0f, 10.0f, 10.0f, 10.0f, 56.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 3.3f, 1000.0f, 220.0f, 220.0f, 2.2f, 2.2f, 100.0f, 1.0f, 0.1f, 0.022f, 0.068f, 0.001f, 0.01f, 4.7e-05f, 0.1f, 0.0022f, 0.022f, 0.001f, 0.001f, 0.001f, 0.001f, 0.0022f, 0.022f, 0.001f, 0.001f, 0.0022f, 0.001f, 0.0068f, 0.12f, 0.00027f, 0.27f, 2.2f, 0.022f, 0.022f, 0.01f, 0.01f, 3.3e-05f, 2.2f, 0.0022f, 0.022f, 2.2f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_VOL, P_DRIVE, P_MOD, P_BLEND, P_BASS, P_MID, P_TREB, P_LOW, P_HIMID, P_K_C4, P_K_C6, P_K_C16, P_K_C10, P_SUPPLY };
#define NET_N 20
#define NET_M 8
#define NET_P 3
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
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CA, CA, CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[6]; int ver; } S;
static struct { float dry, omega, alpha; } Y;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 1, OS_LOG2 };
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
    popt(p[P_K_C4], 1.0f, 470.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C6], 1.0f, 100.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C16], 1.0f, 220.0f, 0.001f, &r[M_C16]);
    popt(p[P_K_C10], 1.0f, 220.0f, 0.001f, &r[M_C10]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.3f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: input follower; its output is also the clean path | nodes 1 IN 2 a 3 b */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 3);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R1]);
    net_rail(3, v_VB, r[M_R2]);
    net_finish(&S.s[0], 0, 3, 1.0f, full, 0);

    /* 2: ten times, Low, Hi-mid, Drive | nodes 1 IN 2 m 3 o1 4 VB 5 MID 6 n 7 x 8 o2 9 h 10 l 11 r 12 y 13 o3 14 y1 15 y2 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 15);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_res(1, 2, r[M_R3]);
    net_res(2, 3, r[M_R4]);
    net_rail(5, v_VB, 1e-6f);
    net_opsat(4, 2, 3, 5, ((va / 2.0f) - 1.0f));
    net_cap(3, 6, (r[M_C2] + k_ifgt(p[P_LOW], 0.5f, r[M_C4], 0.0f)));
    net_res(6, 7, r[M_R5]);
    net_res(7, 8, r[M_R6]);
    net_rail(5, v_VB, 1e-6f);
    net_opsat(4, 7, 8, 5, ((va / 2.0f) - 1.0f));
    net_cap(7, 9, r[M_C5]);
    net_res(6, 10, r[M_R7]);
    net_res(10, 9, r[M_R11]);
    net_res(9, 11, r[M_R9]);
    net_res(8, 11, r[M_R8]);
    net_cap(10, 11, r[M_C6]);
    net_res(9, 10, pot(k_ifgt(p[P_HIMID], 0.5f, 0.01f, 10000000.0f)));
    net_res(9, 11, pot(k_ifgt(p[P_HIMID], 0.5f, 10000000.0f, r[M_R10])));
    net_rail(5, v_VB, 1e-6f);
    net_opsat(8, 12, 13, 5, ((va / 2.0f) - 1.0f));
    net_res(12, 13, r[M_R13]);
    net_cap(12, 13, r[M_C7]);
    net_cap(12, 14, r[M_C8]);
    net_res(14, 15, r[M_R14]);
    net_res(15, 4, pot(((r[M_PD] * (1.0f - k_rlog(p[P_DRIVE]))) + 0.01f)));
    net_finish(&S.s[1], 3, 13, 1.0f, full, 0);

    /* 3: Omega | nodes 1 IN 2 t1 3 t2 4 j 5 a1 6 p 7 q 8 a2 9 s */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R15]);
    net_cap(2, 0, r[M_C10]);
    net_res(2, 3, r[M_R16]);
    net_cap(1, 3, r[M_C9]);
    net_res(3, 4, r[M_R17]);
    net_cap(4, 5, r[M_C11]);
    net_res(4, 6, r[M_R18]);
    net_cap(6, 0, r[M_C12]);
    net_opamp(6, 5, 5);
    net_res(5, 7, r[M_R19]);
    net_cap(7, 8, r[M_C13]);
    net_res(7, 9, r[M_R20]);
    net_cap(9, 0, r[M_C14]);
    net_opamp(9, 8, 8);
    net_finish(&S.s[2], 0, 8, 1.0f, full, 0);

    /* 4: Alpha with its notch | nodes 1 IN 2 u1 3 u2 4 k 5 b1 6 v 7 w 8 b2 9 z 10 g 11 g1 12 g2 13 g3 14 b3 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 14);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R21]);
    net_cap(2, 0, r[M_C16]);
    net_res(2, 3, r[M_R22]);
    net_cap(1, 3, r[M_C15]);
    net_res(3, 4, r[M_R23]);
    net_cap(4, 5, r[M_C17]);
    net_res(4, 6, r[M_R24]);
    net_cap(6, 0, r[M_C18]);
    net_opamp(6, 5, 5);
    net_res(5, 7, r[M_R25]);
    net_cap(7, 8, r[M_C19]);
    net_res(7, 9, r[M_R26]);
    net_cap(9, 0, r[M_C20]);
    net_opamp(9, 8, 8);
    net_res(8, 10, r[M_R27]);
    net_cap(10, 11, r[M_C21]);
    net_res(11, 12, r[M_R30]);
    net_rail(12, v_VB, r[M_R31]);
    net_cap(12, 13, r[M_C22]);
    net_opamp(11, 13, 13);
    net_opamp(10, 14, 14);
    net_finish(&S.s[3], 0, 14, 1.0f, full, 0);

    /* 5: dip, Bass, Treble | nodes 1 IN 2 t 3 t1 4 t2 5 t3 6 e0 7 e 8 b3 9 bw 10 b1 11 o6 12 m6 13 d3 14 dw 15 d1 16 VB 17 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 17);
    net_in(1, 1.0f, v_VB);
    net_rail(16, v_VB, 1e-6f);
    net_res(1, 2, r[M_R32]);
    net_cap(2, 3, r[M_C23]);
    net_res(3, 4, r[M_R35]);
    net_res(4, 16, r[M_R36]);
    net_cap(4, 5, r[M_C24]);
    net_opamp(3, 5, 5);
    net_opamp(2, 6, 6);
    net_cap(6, 7, r[M_C25]);
    net_res(7, 8, r[M_R37]);
    net_res(8, 9, pot(((r[M_PB] * (1.0f - k_lin(p[P_BASS]))) + 0.01f)));
    net_res(9, 10, pot(((r[M_PB] * k_lin(p[P_BASS])) + 0.01f)));
    net_cap(8, 9, r[M_C26]);
    net_cap(9, 10, r[M_C27]);
    net_res(10, 11, r[M_R38]);
    net_res(9, 12, r[M_R39]);
    net_cap(7, 13, r[M_C28]);
    net_res(13, 14, pot(((r[M_PT] * (1.0f - k_lin(p[P_TREB]))) + 0.01f)));
    net_res(14, 15, pot(((r[M_PT] * k_lin(p[P_TREB])) + 0.01f)));
    net_cap(15, 11, r[M_C29]);
    net_res(14, 12, r[M_R40]);
    net_res(12, 11, r[M_R41]);
    net_cap(12, 11, r[M_C30]);
    net_rail(17, v_VB, 1e-6f);
    net_opsat(16, 12, 11, 17, ((va / 2.0f) - 1.0f));
    net_finish(&S.s[4], 0, 11, 1.0f, full, 0);

    /* 6: Mid, output | nodes 1 IN 2 n8 3 m8 4 o8 5 mw 6 q3 7 q1 8 VB 9 MID 10 ou */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, v_VB);
    net_rail(8, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C31]);
    net_res(2, 3, r[M_R42]);
    net_res(3, 4, r[M_R43]);
    net_cap(3, 5, r[M_C32]);
    net_res(2, 6, r[M_R44]);
    net_res(6, 5, pot(((r[M_PB] * (1.0f - k_lin(p[P_MID]))) + 0.01f)));
    net_res(5, 7, pot(((r[M_PB] * k_lin(p[P_MID])) + 0.01f)));
    net_cap(6, 7, r[M_C33]);
    net_res(7, 4, r[M_R45]);
    net_cap(4, 10, r[M_C34]);
    net_res(10, 0, r[M_R47] + r[M_R48]);
    net_rail(9, v_VB, 1e-6f);
    net_opsat(8, 3, 4, 9, ((va / 2.0f) - 1.0f));
    net_finish(&S.s[5], 0, 10, 1.8f, full, 0);
    float a = k_alog(p[P_VOL]), m = k_lin(p[P_MOD]), b = k_lin(p[P_BLEND]), up = r[M_PM] * m * (1.0f - m) + r[M_PL] * (1.0f - a), dn = r[M_PL] * a, rv = up * dn / (up + dn), t = 1.0f / (rv + r[M_PB]);      /* the Blend pot between the clean path and the Level pot's wiper */
    Y.dry = (rv + r[M_PB] * (1.0f - b)) * t;
    float ga = 1.0f / (r[M_PM] * (1.0f - m) + 0.01f), gb = 1.0f / (r[M_PM] * m + 0.01f), w = r[M_PB] * b * t * a / (ga + gb + 1.0f / r[M_PL]);      /* the Mod pot between two op-amps, the Level pot below it */
    Y.omega = w * ga, Y.alpha = w * gb;
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 1, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0)
#define STEP1(in) net_fstep(&S.s[1], (in), 5, 3, newton0, (const uint32_t[]){ 23, 23, 31 }, \
                         (const uint32_t[]){ 7, 3, 7, 7, 7 }, \
                         (const uint32_t[]){ 23, 23, 23, 31, 23 }, 7u, 31u, 31u, 7u, 1, 0)
#define STEP2(in) net_fstep(&S.s[2], (in), 6, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0, 0, 0, 0 }, \
                         (const uint32_t[]){ 15, 15, 15, 15, 63, 63 }, 0u, 63u, 63u, 0u, 1, 0)
#define STEP3(in) net_fstep(&S.s[3], (in), 8, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0, 0, 0, 0, 0, 0 }, \
                         (const uint32_t[]){ 15, 15, 15, 15, 63, 63, 255, 255 }, 0u, 255u, 255u, 0u, 1, 0)
#define STEP4(in) net_fstep(&S.s[4], (in), 8, 1, newton1, (const uint32_t[]){ 255 }, \
                         (const uint32_t[]){ 0, 0, 1, 1, 1, 1, 1, 1 }, \
                         (const uint32_t[]){ 3, 3, 255, 255, 255, 255, 255, 255 }, 1u, 255u, 255u, 1u, 1, 1)
#define STEP5(in) net_fstep(&S.s[5], (in), 4, 1, newton1, (const uint32_t[]){ 7 }, \
                         (const uint32_t[]){ 1, 1, 1, 1 }, \
                         (const uint32_t[]){ 7, 7, 7, 15 }, 1u, 15u, 15u, 1u, 1, 1)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float d = STEP0(x[i]), w = STEP1(d);
        w = Y.dry * d + Y.omega * STEP2(w) + Y.alpha * STEP3(w);
        w = STEP4(w);
        x[i] = STEP5(w);
    }
}
