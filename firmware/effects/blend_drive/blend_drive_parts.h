/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Values. */
#ifndef BLD_PARTS_H
#define BLD_PARTS_H
#define FS_KHZ 44.1f
#define BLD_OUT 2.0f
#define N_VER 4
#define PG 100.0f
#define PT 10.0f
#define PV 10.0f
#define RWIP 0.01f
#define RLOAD 90.9090909f
enum { M_C1, M_R1, M_R2, M_C3, M_C5, M_R6, M_R7, M_C16, M_R19, M_R10, M_R11, M_C7, M_R12, M_C8, M_C9, M_R13, M_C10, M_R16, M_C11, M_R15, M_R17, M_C12, M_R18, M_R5, M_C4, M_R8, M_C6, M_R9, M_R20, M_C13, M_R22, M_R21, M_R24, M_R23, M_C14, M_C15, M_R25, M_DP, M_DN, M_AMP, M_N };
static const float bld_parts[N_VER][M_N] = {
    {  0.1f, 10.0f, 1000.0f, 0.1f, 0.068f, 10.0f, 1.5f, 1.0f, 15.0f, 2.0f, 15.0f, 0.082f, 422.0f, 0.00039f, 1.0f, 1.0f, 1.0f, 47.0f, 0.0022f, 22.0f, 27.0f, 0.027f, 12.0f, 5.1f, 0.068f, 1.5f, 0.39f, 1.0f, 392.0f, 0.00082f, 100.0f, 1.8f, 100.0f, 4.7f, 0.0039f, 4.7f, 0.56f, 2.0f, 2.0f, 1.0f },
    { /* Schottky */ 0.1f, 10.0f, 1000.0f, 0.1f, 0.068f, 10.0f, 1.5f, 1.0f, 15.0f, 2.0f, 15.0f, 0.082f, 422.0f, 0.00039f, 1.0f, 1.0f, 1.0f, 47.0f, 0.0022f, 22.0f, 27.0f, 0.027f, 12.0f, 5.1f, 0.068f, 1.5f, 0.39f, 1.0f, 392.0f, 0.00082f, 100.0f, 1.8f, 100.0f, 4.7f, 0.0039f, 4.7f, 0.56f, 4.0f, 4.0f, 1.0f },
    { /* Tone mod */ 0.1f, 10.0f, 1000.0f, 0.1f, 0.068f, 10.0f, 1.5f, 1.0f, 15.0f, 2.0f, 15.0f, 0.082f, 422.0f, 0.00039f, 1.0f, 1.0f, 1.0f, 47.0f, 0.0022f, 22.0f, 27.0f, 0.027f, 12.0f, 5.1f, 0.068f, 1.5f, 0.39f, 1.0f, 392.0f, 0.00082f, 100.0f, 1.8f, 100.0f, 4.7f, 0.0082f, 4.7f, 0.56f, 2.0f, 2.0f, 1.0f },
    { /* Bass mod */ 0.39f, 10.0f, 1000.0f, 0.1f, 0.068f, 10.0f, 1.5f, 1.0f, 15.0f, 2.0f, 15.0f, 0.082f, 422.0f, 0.00039f, 1.0f, 1.0f, 1.0f, 47.0f, 0.0022f, 22.0f, 27.0f, 0.027f, 12.0f, 5.1f, 0.068f, 1.5f, 0.39f, 1.0f, 392.0f, 0.00082f, 100.0f, 1.8f, 100.0f, 4.7f, 0.0039f, 4.7f, 0.56f, 2.0f, 2.0f, 1.0f },
};
/* log2(e) / (n Vt), log2(Is), Is: silicon, germanium, red LED, Schottky, none, two silicon in series */
static const float bld_diodes[6][3] = {
    { 31.8551673f, -18.5981448f, 2.52e-06f },
    { 42.9309639f, -12.2877124f, 0.0002f },
    { 27.9051265f, -49.565887f, 1.2e-15f },
    { 53.1526219f, -16.1242136f, 1.4e-05f },
    { 1.0f, -120.0f, 0.0f },
    { 15.9275836f, -18.5981448f, 2.52e-06f },
};
/* slew V/ms, input range V, output swing from each rail V: TL072, JRC4558, NE5532, MC1458 */
static const float bld_amps[4][3] = {
    { 13000.0f, 0.68967142f, 1.5f },
    { 1000.0f, 0.0530516477f, 1.5f },
    { 9000.0f, 0.143239449f, 1.5f },
    { 500.0f, 0.0795774715f, 1.5f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#endif
