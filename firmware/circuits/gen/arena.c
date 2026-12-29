/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Arena: written by firmware/circuits/kit.py from specs/arena.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R102, M_R104, M_R105, M_R106, M_R107, M_R177, M_R112A, M_R112, M_R113, M_R114, M_R173, M_R168, M_R111, M_R115, M_R116, M_R117, M_R118, M_R119, M_R120, M_R121, M_R122, M_R123, M_R125, M_R126, M_R127, M_R130, M_R131, M_R132, M_RV, M_C103, M_C103A, M_C137, M_C104, M_C106, M_C108A, M_C108, M_C109, M_C136, M_C134, M_C133, M_C107, M_C110, M_C111, M_C112, M_C113, M_C114, M_C115, M_C116, M_C117, M_ND, M_BE, M_VT, M_N };
static const float parts[N_VER][M_N] = {
    { /* Drawing */ 2.2f, 160.0f, 56.0f, 6800.0f, 5100.0f, 1.0f, 0.56f, 3.3f, 33.0f, 1000.0f, 1.0f, 22.0f, 18.0f, 2.7f, 82.0f, 8.2f, 100.0f, 100.0f, 100.0f, 47.0f, 100.0f, 100.0f, 13.0f, 13.0f, 3.9f, 120.0f, 100.0f, 560.0f, 10.0f, 0.001f, 0.015f, 0.015f, 10.0f, 0.082f, 0.082f, 0.015f, 0.01f, 0.00022f, 0.005f, 0.047f, 0.01f, 0.033f, 0.001f, 0.012f, 8.2e-05f, 0.0027f, 0.047f, 0.001f, 0.0047f, 3.0f, 1.0f, 1.0f },
    { /* As found */ 2.2f, 160.0f, 56.0f, 6800.0f, 5100.0f, 1.0f, 0.56f, 3.3f, 33.0f, 4700.0f, 1.0f, 22.0f, 18.0f, 2.7f, 82.0f, 8.2f, 100.0f, 100.0f, 100.0f, 47.0f, 100.0f, 100.0f, 13.0f, 13.0f, 3.9f, 120.0f, 100.0f, 560.0f, 10.0f, 0.001f, 0.015f, 0.015f, 10.0f, 0.082f, 0.082f, 0.015f, 0.0047f, 0.00022f, 0.005f, 0.047f, 0.01f, 0.033f, 0.001f, 0.012f, 8.2e-05f, 0.0027f, 0.047f, 0.001f, 0.0047f, 3.0f, 1.0f, 1.0f },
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
enum { P_VOL, P_VERSION, P_MODE, P_SENS, P_COMP, P_K_ND, P_K_C103, P_K_C103A, P_K_C106, P_K_R114, P_K_C109, P_K_C112, P_K_C114, P_K_C115 };
#define NET_N 13
#define NET_M 7
#define NET_P 4
#ifndef NET_WORK
#define NET_WORK 200
#endif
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
#define CTYPE { CF, CF, CJ, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 3 }, { 0, 3 } }
#define CTYPE { CA, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[7]; int ver; } S;
static struct { float v; int mode; } Y;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 5, OS_LOG2 };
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
    popt(p[P_K_C103], 0.1f, 47.0f, 0.001f, &r[M_C103]);
    popt(p[P_K_C103A], 0.5f, 100.0f, 0.001f, &r[M_C103A]);
    popt(p[P_K_C103A], 0.5f, 100.0f, 0.001f, &r[M_C137]);
    popt(p[P_K_C106], 5.0f, 1000.0f, 0.001f, &r[M_C106]);
    popt(p[P_K_R114], 47.0f, 4700.0f, 1.0f, &r[M_R114]);
    popt(p[P_K_C109], 0.5f, 100.0f, 0.001f, &r[M_C109]);
    popt(p[P_K_C112], 1.0f, 100.0f, 0.001f, &r[M_C112]);
    popt(p[P_K_C114], 0.1f, 22.0f, 0.001f, &r[M_C114]);
    popt(p[P_K_C115], 1.0f, 220.0f, 0.001f, &r[M_C115]);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: input, Sens, compressor | nodes 1 IN 2 i 3 h 4 f 5 o 6 MID 7 d 8 g 9 k 10 ko */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C103]);
    net_cap(1, 3, r[M_C103A]);
    net_res(3, 0, r[M_R177]);
    net_cap(3, 2, k_ifgt(p[P_MODE], 0.5f, 1e-07f, r[M_C137]));
    net_res(2, 0, pot((r[M_R102] + (r[M_RV] * k_lin(p[P_SENS])))));
    net_res(4, 5, r[M_R104]);
    net_res(4, 0, r[M_R105]);
    net_cap(4, 7, r[M_C104]);
    net_res(7, 8, r[M_R106]);
    net_res(8, 9, r[M_R107]);
    net_fet(1, 7, 8, 0, r[M_BE], 0.0f - r[M_VT]);
    net_cap(9, 0, r[M_C106]);
    net_dio(CJ, 9, 10, 2.52e-06f, 1.752f);
    net_res(10, 5, pot(k_ifgt(p[P_COMP], 99.5f, 0.001f, (k_alog((100.0f - p[P_COMP])) * 1000.0f))));
    net_rail(6, 0.0f, 1e-6f);
    net_opsat(2, 4, 5, 6, 4.7f);
    net_finish(&S.s[0], 3, 5, 1.0f, full, 0);

    /* 2: Dist and Edge: filter, amplifier, LEDs | nodes 1 IN 2 a 3 b 4 c 5 m 6 p 7 MID 8 l 9 e 10 z 11 q 12 s */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 12);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R112A]);
    net_cap(2, 0, r[M_C108A]);
    net_res(2, 3, r[M_R112]);
    net_cap(3, 0, r[M_C108]);
    net_res(3, 4, r[M_R113]);
    net_cap(4, 5, r[M_C109]);
    net_res(5, 6, r[M_R114]);
    net_cap(5, 6, r[M_C136]);
    net_res(6, 8, r[M_R173]);
    net_dio(CA, 8, 0, d_ND[0], d_ND[1]);
    net_res(8, 9, r[M_R168]);
    net_cap(9, 0, r[M_C134]);
    net_cap(9, 10, r[M_C133]);
    net_res(10, 0, r[M_R115]);
    net_res(10, 11, r[M_R116]);
    net_res(11, 12, r[M_R117]);
    net_cap(12, 0, r[M_C110]);
    net_rail(7, 0.0f, 1e-6f);
    net_opsat(0, 5, 6, 7, 4.7f);
    net_finish(&S.s[1], 1, 10, 1.0f, full, 0);

    /* 3: speaker filter 1 | nodes 1 IN 2 q 3 s 4 n 5 o1 6 t */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R116]);
    net_res(2, 3, r[M_R117]);
    net_cap(3, 0, r[M_C110]);
    net_opamp(2, 4, 5);
    net_res(4, 0, r[M_R118]);
    net_cap(4, 5, r[M_C111]);
    net_res(4, 6, r[M_R119]);
    net_res(6, 5, r[M_R120]);
    net_cap(6, 0, r[M_C112]);
    net_finish(&S.s[2], 0, 5, 1.0f, full, 0);

    /* 4: speaker filter 2 | nodes 1 IN 2 n2 3 o2 4 t2 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R121]);
    net_cap(2, 3, r[M_C113]);
    net_res(2, 4, r[M_R122]);
    net_res(4, 3, r[M_R123]);
    net_cap(4, 0, r[M_C114]);
    net_opamp(0, 2, 3);
    net_finish(&S.s[3], 0, 3, 1.0f, full, 0);

    /* 5: speaker filter 3 | nodes 1 IN 2 u 3 o3 4 n3 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R125]);
    net_cap(2, 0, r[M_C115] * 0.975f);
    net_res(2, 3, r[M_R126]);
    net_res(2, 4, r[M_R127]);
    net_cap(4, 3, r[M_C116] * 0.975f);
    net_opamp(0, 4, 3);
    net_finish(&S.s[4], 0, 3, 1.0f, full, 0);

    /* 6: Clean 1 | nodes 1 IN 2 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 2);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R111]);
    net_cap(1, 2, r[M_C107]);
    net_res(2, 0, r[M_R115]);
    net_res(2, 0, r[M_R116]);
    net_finish(&S.s[5], 0, 2, 1.0f, full, 0);

    /* 7: Clean 2 and its filter | nodes 1 IN 2 e2 3 n4 4 v4 5 o4 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R111]);
    net_cap(1, 2, r[M_C107]);
    net_res(2, 3, r[M_R130]);
    net_res(3, 4, r[M_R131]);
    net_res(4, 5, r[M_R132]);
    net_cap(4, 5, r[M_C117]);
    net_opamp(0, 3, 5);
    net_finish(&S.s[6], 0, 5, 5.0f, full, 0);
    Y.v = 0.5f * k_alog(p[P_VOL]);                                /* the other filter's 2.2 k halves it */
    Y.mode = pick(p[P_MODE], 4);
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 5, 4, newton0, (const uint32_t[]){ 31, 31, 31, 31 }, \
                         (const uint32_t[]){ 0, 0, 0, 3, 12 }, \
                         (const uint32_t[]){ 7, 7, 7, 31, 31 }, 15u, 23u, 31u, 15u, 1, 1)
#define STEP1(in) net_fstep(&S.s[1], (in), 7, 2, newton1, (const uint32_t[]){ 127, 15 }, \
                         (const uint32_t[]){ 2, 2, 2, 2, 3, 3, 3 }, \
                         (const uint32_t[]){ 7, 7, 7, 15, 127, 127, 127 }, 3u, 127u, 127u, 3u, 1, 1)
#define STEP2(in) net_fstep(&S.s[2], (in), 3, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0 }, \
                         (const uint32_t[]){ 1, 7, 7 }, 0u, 7u, 7u, 0u, 1, 0)
#define STEP3(in) net_fstep(&S.s[3], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 3, 3 }, 0u, 3u, 3u, 0u, 1, 0)
#define STEP4(in) net_fstep(&S.s[4], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 3, 3 }, 0u, 3u, 3u, 0u, 1, 0)
#define STEP5(in) net_fstep(&S.s[5], (in), 1, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0)
#define STEP6(in) net_fstep(&S.s[6], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 1, 3 }, 0u, 3u, 3u, 0u, 1, 0)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float o = STEP0(x[i]);
        o = Y.mode == 3 ? STEP6(o) : STEP4(STEP3(STEP2(Y.mode == 2 ? STEP5(o) : STEP1(o))));
        x[i] = Y.v * o * (Y.mode == 3 ? 1.0f : 5.0f);
    }
}
