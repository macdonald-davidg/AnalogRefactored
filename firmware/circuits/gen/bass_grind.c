/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Bass Grind: written by firmware/circuits/kit.py from specs/bass_grind.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R30, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_C19, M_C20, M_C21, M_C22, M_CX, M_PD, M_PE, M_PV, M_PB, M_JB, M_JV, M_RJ, M_BN, M_BP, M_VT, M_RO, M_N };
static const float parts[N_VER][M_N] = {
    { /* Modern */ 10.0f, 1000.0f, 100.0f, 1000.0f, 3.3f, 1000.0f, 1000.0f, 200.0f, 6.8f, 22.0f, 470.0f, 470.0f, 1000.0f, 330.0f, 3.3f, 6.8f, 470.0f, 10.0f, 1000.0f, 100.0f, 33.0f, 10.0f, 22.0f, 22.0f, 47.0f, 1.0f, 100.0f, 0.047f, 0.1f, 0.001f, 0.22f, 0.022f, 0.022f, 0.022f, 0.022f, 0.00022f, 0.1f, 2.2e-05f, 0.0047f, 0.022f, 0.22f, 2.2e-05f, 1.0f, 0.00068f, 0.022f, 0.0022f, 0.0022f, 0.0022f, 0.001f, 1.0f, 100000.0f, 100.0f, 100.0f, 100.0f, 100.0f, 1.3f, -0.64f, 400.0f, 1.9f, 0.31f, 1.5f, 13.0f },
    { /* Vintage */ 10.0f, 1000.0f, 100.0f, 1000.0f, 3.3f, 1000.0f, 1000.0f, 261.0f, 6.65f, 22.0f, 470.0f, 470.0f, 1000.0f, 220.0f, 3.3f, 6.65f, 330.0f, 10.0f, 1000.0f, 100.0f, 10.0f, 10.0f, 22.0f, 22.0f, 100.0f, 1.0f, 100.0f, 0.047f, 0.1f, 0.022f, 0.22f, 0.022f, 0.022f, 0.022f, 0.022f, 0.00022f, 0.1f, 0.00022f, 0.0047f, 0.022f, 0.22f, 0.00022f, 1.0f, 0.001f, 0.0047f, 0.001f, 0.001f, 0.0022f, 0.001f, 1.0f, 0.22f, 100.0f, 100.0f, 100.0f, 100.0f, 1.3f, -0.64f, 400.0f, 1.9f, 0.31f, 1.5f, 13.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_VOL, P_DRIVE, P_ERA, P_BLEND, P_VERSION, P_ATTACK, P_GRUNT, P_K_C2, P_K_R14, P_K_R17, P_K_C16, P_K_C17, P_K_C18, P_SUPPLY };
#define NET_N 12
#define NET_M 9
#define NET_P 6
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
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CF, CF, CF, CF }
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 6
#define CMASK { { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CF, CF, CF, CF, CJ, CJ }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[6]; int ver; } S;
static struct { float dry, wet; } Y;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 1, OS_LOG2 };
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
    popt(p[P_K_C2], 0.5f, 220.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_R14], 47.0f, 1000.0f, 1.0f, &r[M_R14]);
    popt(p[P_K_R17], 47.0f, 2000.0f, 1.0f, &r[M_R17]);
    popt(p[P_K_C16], 50.0f, 5000.0f, 1e-06f, &r[M_C16]);
    popt(p[P_K_C17], 1.0f, 220.0f, 0.001f, &r[M_C17]);
    popt(p[P_K_C18], 0.5f, 22.0f, 0.001f, &r[M_C18]);
    popt(p[P_K_C18], 0.5f, 22.0f, 0.001f, &r[M_C19]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;
    const float v_VS = ((2.0f * r[M_VT]) + ((fsqrt((1.0f + ((8.0f * ((r[M_R30] * r[M_BN]) / ((1.0f + fsqrt((r[M_BN] / r[M_BP]))) * (1.0f + fsqrt((r[M_BN] / r[M_BP])))))) * (va - (2.0f * r[M_VT]))))) - 1.0f) / (4.0f * ((r[M_R30] * r[M_BN]) / ((1.0f + fsqrt((r[M_BN] / r[M_BP]))) * (1.0f + fsqrt((r[M_BN] / r[M_BP]))))))));

    /* 1: input buffer; its output is also the clean path | nodes 1 IN 2 a 3 b */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 3);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R1]);
    net_res(3, 0, r[M_R2]);
    net_finish(&S.s[0], 0, 3, 1.0f, full, 0);

    /* 2: JFET stage with a JFET as its load, notch, Attack | nodes 1 IN 2 a 3 g 4 d 5 s 6 VA 7 k 8 e 9 t1 10 t2 11 h 12 p */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 12);
    net_in(1, 1.0f, v_VB);
    net_rail(6, va, 1e-6f);
    net_cap(1, 2, r[M_C2]);
    net_res(2, 3, r[M_R3]);
    net_res(3, 0, r[M_R4]);
    net_fet(1, 4, 3, 5, r[M_JB], r[M_JV]);
    net_res(5, 0, r[M_R5]);
    net_cap(5, 0, r[M_C3]);
    net_res(4, 5, r[M_RJ]);
    net_fet(1, 6, 7, 4, r[M_JB], r[M_JV]);
    net_res(6, 4, r[M_RJ]);
    net_res(6, 7, r[M_R6]);
    net_res(7, 0, r[M_R7]);
    net_cap(7, 4, r[M_C4]);
    net_res(4, 8, r[M_R8]);
    net_cap(4, 9, r[M_C5]);
    net_res(9, 0, r[M_R9]);
    net_cap(9, 10, r[M_C6]);
    net_res(10, 0, r[M_R10]);
    net_cap(10, 8, r[M_C7]);
    net_res(8, 11, r[M_R11]);
    net_res(11, 0, r[M_R12]);
    net_cap(11, 8, k_ifgt(p[P_ATTACK], 0.5f, 0.0f, r[M_C8]));
    net_cap(11, 0, k_ifgt(p[P_ATTACK], 1.5f, r[M_C8], 0.0f));
    net_cap(11, 12, r[M_C9]);
    net_rail(12, v_VB, r[M_R13]);
    net_finish(&S.s[1], 4, 12, 1.0f, full, 0);

    /* 3: op-amp, Drive | nodes 1 IN 2 m 3 o 4 VB 5 dk 6 dv */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_res(2, 5, r[M_R15]);
    net_cap(5, 6, r[M_CX]);
    net_res(6, 4, pot((r[M_PD] * k_alog((100.0f - p[P_DRIVE])))));
    net_res(2, 3, r[M_R14]);
    net_cap(2, 3, r[M_C10]);
    net_opsat(1, 2, 3, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[2], 0, 3, 1.0f, full, 0);

    /* 4: CMOS inverter, Grunt | nodes 1 IN 2 j 3 ig 4 VA 5 io 6 VS 7 y 8 n */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, v_VB);
    net_rail(4, va, 1e-6f);
    net_rail(6, v_VS, 1e-6f);
    net_cap(1, 2, (r[M_C11] + k_ifgt(p[P_GRUNT], 1.5f, r[M_C13], k_ifgt(p[P_GRUNT], 0.5f, r[M_C12], 0.0f))));
    net_res(2, 3, r[M_R16]);
    net_fet(-1, 5, 3, 6, r[M_BP], r[M_VT]);
    net_fet(1, 5, 3, 0, r[M_BN], r[M_VT]);
    net_res(5, 6, r[M_RO]);
    net_res(5, 0, r[M_RO]);
    net_res(3, 5, r[M_R17]);
    net_cap(3, 5, r[M_C14]);
    net_cap(5, 7, r[M_C15]);
    net_res(7, 8, r[M_R18]);
    net_rail(8, v_VB, r[M_R19]);
    net_dio(CJ, 3, 4, 2.52e-06f, 1.752f);
    net_dio(CJ, 0, 3, 2.52e-06f, 1.752f);
    net_finish(&S.s[3], 4, 8, 1.0f, full, 0);

    /* 5: Era and the low-passes | nodes 1 IN 2 la 3 c 4 q 5 f 6 lp 7 u 8 z 9 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R20]);
    net_cap(2, 0, r[M_C17]);
    net_res(2, 3, pot((r[M_R21] + (r[M_PE] * k_lin(p[P_ERA])))));
    net_cap(1, 3, r[M_C16]);
    net_res(3, 4, r[M_R22]);
    net_cap(4, 5, r[M_C18]);
    net_res(4, 6, r[M_R23]);
    net_cap(6, 0, r[M_C19]);
    net_opamp(6, 5, 5);
    net_res(5, 7, r[M_R24]);
    net_cap(7, 8, r[M_C20]);
    net_res(7, 9, r[M_R25]);
    net_cap(9, 0, r[M_C21]);
    net_opamp(9, 8, 8);
    net_finish(&S.s[4], 0, 8, 1.0f, full, 0);

    /* 6: output | nodes 1 IN 2 o 3 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 3);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C22]);
    net_res(2, 3, r[M_R26]);
    net_res(3, 0, r[M_R27]);
    net_finish(&S.s[5], 0, 3, 1.8f, full, 0);
    float a = k_alog(p[P_VOL]), b = k_lin(p[P_BLEND]), rv = r[M_PV] * a * (1.0f - a), t = 1.0f / (rv + r[M_PB]);      /* the Blend pot between the clean path and the Level pot's wiper */
    Y.dry = (rv + r[M_PB] * (1.0f - b)) * t;
    Y.wet = a * r[M_PB] * b * t;
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 1, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0)
#define STEP1(in) net_fstep(&S.s[1], (in), 9, 4, newton0, (const uint32_t[]){ 511, 511, 510, 510 }, \
                         (const uint32_t[]){ 0, 15, 15, 15, 15, 15, 15, 15, 15 }, \
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128, 256 }, 3u, 1u, 510u, 15u, 0, 0)
#define STEP2(in) net_fstep(&S.s[2], (in), 2, 1, newton1, (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1, 1 }, \
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 1)
#define STEP3(in) net_fstep(&S.s[3], (in), 3, 6, newton2, (const uint32_t[]){ 7, 7, 7, 7, 7, 7 }, \
                         (const uint32_t[]){ 63, 63, 63 }, \
                         (const uint32_t[]){ 1, 2, 4 }, 63u, 7u, 7u, 63u, 1, 2)
#define STEP4(in) net_fstep(&S.s[4], (in), 6, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0, 0, 0, 0 }, \
                         (const uint32_t[]){ 15, 15, 15, 15, 63, 63 }, 0u, 63u, 63u, 0u, 1, 0)
#define STEP5(in) net_fstep(&S.s[5], (in), 1, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float d = STEP0(x[i]), w = STEP1(d);
        w = STEP2(w);
        w = STEP3(w);
        w = STEP4(w);
        x[i] = STEP5(Y.dry * d + Y.wet * w);
    }
}
