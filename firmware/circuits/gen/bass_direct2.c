/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Bass Direct2: written by firmware/circuits/kit.py from specs/bass_direct2.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R10, M_R2, M_R16, M_R3, M_R11, M_R22, M_R24, M_R26, M_R23, M_R25, M_R17, M_R12, M_R48, M_R18, M_R49, M_R35, M_R34, M_R50, M_R4, M_R30, M_R51, M_R14, M_R28, M_R53, M_R52, M_R54, M_RA, M_RE, M_RJ, M_PM, M_C4, M_C19, M_C18, M_C17, M_C26, M_C31, M_C32, M_C28, M_C23, M_C14, M_C13, M_C33, M_C34, M_C12, M_C1, M_C22, M_C21, M_C20, M_C29, M_C16, M_C15, M_CL, M_CA, M_CB, M_PP, M_PD, M_PB, M_PL, M_PT, M_PS, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 1000.0f, 100.0f, 2.2f, 22.0f, 100.0f, 3.3f, 330.0f, 3.3f, 330.0f, 10.0f, 22.0f, 22.0f, 10.0f, 22.0f, 33.0f, 33.0f, 1.0f, 10.0f, 22.0f, 10.0f, 3.3f, 1000.0f, 10.0f, 10.0f, 10.0f, 22.0f, 2.2f, 2.2f, 100.0f, 0.047f, 0.022f, 0.022f, 0.022f, 0.022f, 0.01f, 0.0001f, 6.8e-05f, 0.056f, 0.012f, 0.00056f, 0.0027f, 0.0012f, 0.047f, 2.2f, 2.2e-05f, 0.01f, 0.01f, 2.2e-05f, 0.022f, 0.022f, 0.056f, 0.018f, 0.082f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 6.0f },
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
enum { P_VOL, P_BLEND, P_PRES, P_DRIVE, P_BASS, P_MID, P_TREB, P_BSH, P_MSH, P_K_ND, P_K_C4, P_K_C19, P_K_C28, P_K_C33, P_SUPPLY };
#define NET_N 13
#define NET_M 6
#define NET_P 2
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
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[10]; int ver; } S;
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
    popt(p[P_K_C4], 1.0f, 220.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C19], 1.0f, 220.0f, 0.001f, &r[M_C19]);
    popt(p[P_K_C19], 1.0f, 220.0f, 0.001f, &r[M_C18]);
    popt(p[P_K_C19], 1.0f, 220.0f, 0.001f, &r[M_C17]);
    popt(p[P_K_C28], 10.0f, 5000.0f, 1e-06f, &r[M_C28]);
    popt(p[P_K_C33], 0.1f, 22.0f, 0.001f, &r[M_C33]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.6f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: input; also the clean way to Blend | nodes 1 IN 2 a 3 p */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 3);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C4]);
    net_res(2, 3, r[M_R10]);
    net_rail(3, v_VB, r[M_R2]);
    net_finish(&S.s[0], 0, 3, 1.0f, full, 0);

    /* 2: scoop, Presence | nodes 1 IN 2 m 3 q 4 n 5 r 6 f 7 o 8 MID 9 g 10 h */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C19]);
    net_rail(2, v_VB, r[M_R3]);
    net_cap(2, 3, r[M_C18]);
    net_rail(3, v_VB, r[M_R11]);
    net_cap(4, 3, r[M_C17]);
    net_res(1, 4, r[M_R16]);
    net_cap(4, 5, r[M_C26]);
    net_rail(5, v_VB, r[M_R22]);
    net_res(6, 7, r[M_R26]);
    net_cap(6, 7, r[M_C32]);
    net_cap(6, 9, r[M_C31]);
    net_res(9, 10, r[M_R24]);
    net_rail(10, v_VB, pot((r[M_PP] * (1.0f - k_lin(p[P_PRES])))));
    net_rail(8, v_VB, 1e-6f);
    net_opsat(5, 6, 7, 8, ((va / 2.0f) - 0.05f));
    net_finish(&S.s[1], 0, 7, 1.0f, full, 0);

    /* 3: Drive | nodes 1 IN 2 f1 3 o1 4 MID 5 g1 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, v_VB);
    net_res(2, 3, r[M_R25]);
    net_cap(2, 3, r[M_C28]);
    net_dio(CA, 2, 3, d_ND[0], d_ND[1]);
    net_res(2, 5, r[M_R23]);
    net_rail(5, v_VB, pot((r[M_PD] * (1.0f - k_lin(p[P_DRIVE])))));
    net_rail(4, v_VB, 1e-6f);
    net_opsat(1, 2, 3, 4, ((va / 2.0f) - 0.05f));
    net_finish(&S.s[2], 1, 3, 1.0f, full, 0);

    /* 4: speaker filter | nodes 1 IN 2 x 3 y 4 v 5 z 6 o2 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R17]);
    net_rail(2, v_VB, r[M_R12]);
    net_res(2, 3, r[M_R48]);
    net_res(3, 4, r[M_R18]);
    net_cap(4, 0, r[M_C23]);
    net_res(3, 5, r[M_R49]);
    net_cap(5, 0, r[M_C13] * 0.978f);
    net_opamp(5, 6, 6);
    net_cap(3, 6, r[M_C14] * 0.978f);
    net_finish(&S.s[3], 0, 6, 1.0f, full, 0);

    /* 5: speaker filter, second half | nodes 1 IN 2 u 3 w 4 o3 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R35]);
    net_res(2, 3, r[M_R34]);
    net_cap(3, 0, r[M_C34] * 0.978f);
    net_opamp(3, 4, 4);
    net_cap(2, 4, r[M_C33] * 0.978f);
    net_finish(&S.s[4], 0, 4, 1.0f, full, 0);

    /* 6: Blend and Level, from the effect | nodes 1 IN 2 bw 3 j 4 bd 5 l */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C12]);
    net_res(2, 3, pot((r[M_PB] * (1.0f - k_lin(p[P_BLEND])))));
    net_res(3, 4, pot((r[M_PB] * k_lin(p[P_BLEND]))));
    net_cap(4, 0, r[M_C1]);
    net_res(3, 5, pot((r[M_PL] * (1.0f - k_alog(p[P_VOL])))));
    net_rail(5, v_VB, pot(((r[M_PL] * k_alog(p[P_VOL])) + r[M_R50])));
    net_finish(&S.s[5], 0, 5, 1.0f, full, 0);

    /* 7: Blend and Level, from the clean bass | nodes 1 IN 2 bw 3 j 4 bd 5 l */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, v_VB);
    net_cap(0, 2, r[M_C12]);
    net_res(2, 3, pot((r[M_PB] * (1.0f - k_lin(p[P_BLEND])))));
    net_res(3, 4, pot((r[M_PB] * k_lin(p[P_BLEND]))));
    net_cap(4, 1, r[M_C1]);
    net_res(3, 5, pot((r[M_PL] * (1.0f - k_alog(p[P_VOL])))));
    net_rail(5, v_VB, pot(((r[M_PL] * k_alog(p[P_VOL])) + r[M_R50])));
    net_finish(&S.s[6], 0, 5, 1.0f, full, 0);

    /* 8: amplifier behind Level | nodes 1 IN 2 f4 3 o4 4 VB 5 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_res(1, 2, r[M_R4]);
    net_res(2, 3, r[M_R30]);
    net_cap(2, 3, r[M_C22]);
    net_rail(5, v_VB, 1e-6f);
    net_opsat(4, 2, 3, 5, ((va / 2.0f) - 0.05f));
    net_finish(&S.s[7], 0, 3, 1.0f, full, 0);

    /* 9: Mid | nodes 1 IN 2 f6 3 o6 4 ma 5 mw 6 mb 7 mj 8 VB 9 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, v_VB);
    net_rail(8, v_VB, 1e-6f);
    net_res(1, 2, r[M_RA]);
    net_res(2, 3, r[M_RA]);
    net_res(1, 4, r[M_RE]);
    net_res(4, 5, pot((r[M_PM] * (1.0f - k_lin(p[P_MID])))));
    net_res(5, 6, pot((r[M_PM] * k_lin(p[P_MID]))));
    net_res(6, 3, r[M_RE]);
    net_cap(4, 6, k_ifgt(p[P_MSH], 0.5f, (r[M_CA] * 0.45f), r[M_CA]));
    net_cap(5, 7, k_ifgt(p[P_MSH], 0.5f, (r[M_CB] * 0.45f), r[M_CB]));
    net_res(7, 2, r[M_RJ]);
    net_rail(9, v_VB, 1e-6f);
    net_opsat(8, 2, 3, 9, ((va / 2.0f) - 0.05f));
    net_finish(&S.s[8], 0, 3, 1.0f, full, 0);

    /* 10: Bass, Treble | nodes 1 IN 2 ta 3 tb 4 tw 5 tc 6 out 7 f5 8 ba 9 bw5 10 bc 11 VB 12 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 12);
    net_in(1, 1.0f, v_VB);
    net_rail(11, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C21]);
    net_res(2, 3, r[M_R51]);
    net_res(3, 4, pot((r[M_PT] * (1.0f - k_lin(p[P_TREB])))));
    net_res(4, 5, pot((r[M_PT] * k_lin(p[P_TREB]))));
    net_cap(5, 6, r[M_C20]);
    net_res(4, 7, r[M_R14]);
    net_res(1, 8, r[M_R52]);
    net_res(8, 9, pot((r[M_PS] * (1.0f - k_lin(p[P_BASS])))));
    net_res(9, 10, pot((r[M_PS] * k_lin(p[P_BASS]))));
    net_res(10, 6, r[M_R54]);
    net_cap(8, 9, k_ifgt(p[P_BSH], 0.5f, r[M_CL], r[M_C16]));
    net_cap(9, 10, k_ifgt(p[P_BSH], 0.5f, r[M_CL], r[M_C15]));
    net_res(9, 7, r[M_R53]);
    net_res(7, 6, r[M_R28]);
    net_cap(7, 6, r[M_C29]);
    net_rail(12, v_VB, 1e-6f);
    net_opsat(11, 7, 6, 12, ((va / 2.0f) - 0.05f));
    net_finish(&S.s[9], 0, 6, 6.0f, full, 0);
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 1, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0)
#define STEP1(in) net_fstep(&S.s[1], (in), 6, 1, newton0, (const uint32_t[]){ 63 }, \
                         (const uint32_t[]){ 0, 0, 0, 0, 1, 1 }, \
                         (const uint32_t[]){ 1, 2, 4, 8, 63, 47 }, 1u, 63u, 63u, 1u, 1, 1)
#define STEP2(in) net_fstep(&S.s[2], (in), 1, 2, newton1, (const uint32_t[]){ 1, 1 }, \
                         (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1 }, 3u, 1u, 1u, 3u, 1, 1)
#define STEP3(in) net_fstep(&S.s[3], (in), 3, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0 }, \
                         (const uint32_t[]){ 7, 7, 7 }, 0u, 7u, 7u, 0u, 1, 0)
#define STEP4(in) net_fstep(&S.s[4], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 3, 3 }, 0u, 3u, 3u, 0u, 1, 0)
#define STEP5(in) net_fstep(&S.s[5], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 1, 2 }, 0u, 3u, 3u, 0u, 1, 0)
#define STEP6(in) net_fstep(&S.s[6], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 1, 2 }, 0u, 3u, 3u, 0u, 1, 0)
#define STEP7(in) net_fstep(&S.s[7], (in), 1, 1, newton0, (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 1u, 1, 1)
#define STEP8(in) net_fstep(&S.s[8], (in), 2, 1, newton0, (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1, 1 }, \
                         (const uint32_t[]){ 3, 3 }, 1u, 3u, 3u, 1u, 1, 1)
#define STEP9(in) net_fstep(&S.s[9], (in), 5, 1, newton0, (const uint32_t[]){ 31 }, \
                         (const uint32_t[]){ 1, 1, 1, 1, 1 }, \
                         (const uint32_t[]){ 31, 31, 31, 31, 31 }, 1u, 31u, 31u, 1u, 1, 1)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float p = STEP0(x[i]);
        x[i] = STEP9(STEP8(STEP7(STEP5(STEP4(STEP3(STEP2(STEP1(p))))) + STEP6(p))));
    }
}
