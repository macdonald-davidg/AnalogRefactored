/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Values. */
#ifndef TS_PARTS_H
#define TS_PARTS_H
#define FS_KHZ 44.1f
#define TS_OUT 6.0f
#define N_VER 7
#define Q_VT 0.02585f
#define Q_BETA 300.0f
#define Q_VBE 0.6f
#define R_AMP 1000.0f
#define R_E 10.0f
enum { M_C1, M_R1, M_R2, M_C2, M_R5, M_R6, M_C3, M_R7, M_PD, M_C4, M_R8, M_C5, M_R16, M_C9, M_R11, M_R17, M_C6, M_C8, M_R18, M_PV, M_RW, M_C10, M_R12, M_R15, M_C11, M_R13, M_DP, M_DN, M_AMP, M_LIN, M_INV, M_N };
static const float ts_parts[N_VER][M_N] = {
    {  0.022f, 1.0f, 510.0f, 1.0f, 10.0f, 4.7f, 0.047f, 51.0f, 500.0f, 5.1e-05f, 1.0f, 0.22f, 10.0f, 0.22f, 0.22f, 1.0f, 0.0f, 1.0f, 1.0f, 100.0f, 510.0f, 0.1f, 510.0f, 0.1f, 10.0f, 10.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f },
    {  0.022f, 1.0f, 510.0f, 1.0f, 10.0f, 4.7f, 0.047f, 51.0f, 500.0f, 5.1e-05f, 1.0f, 0.22f, 10.0f, 0.22f, 0.22f, 1.0f, 0.0f, 1.0f, 1.0f, 100.0f, 510.0f, 0.1f, 510.0f, 0.47f, 10.0f, 100.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f },
    { /* OD-1 */ 0.047f, 1.0f, 470.0f, 0.0047f, 100.0f, 4.7f, 0.047f, 33.0f, 1000.0f, 0.0f, 10.0f, 0.018f, 0.0f, 0.0f, 1.0f, 10.0f, 0.0f, 1.0f, 4.7f, 10.0f, 1000.0f, 0.047f, 1000.0f, 1.0f, 1.0f, 100.0f, 6.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { /* SD-1 */ 0.047f, 10.0f, 470.0f, 0.018f, 100.0f, 4.7f, 0.047f, 33.0f, 1000.0f, 0.0f, 10.0f, 0.018f, 0.0f, 0.027f, 0.47f, 10.0f, 0.01f, 1.0f, 4.7f, 10.0f, 1000.0f, 0.047f, 1000.0f, 1.0f, 1.0f, 100.0f, 6.0f, 1.0f, 1.0f, 1.0f, 0.0f },
    {  0.022f, 1.0f, 510.0f, 1.0f, 10.0f, 2.4f, 0.1f, 20.0f, 500.0f, 5.1e-05f, 1.0f, 0.22f, 10.0f, 0.18f, 0.22f, 1.0f, 0.0f, 1.0f, 1.0f, 100.0f, 510.0f, 0.1f, 510.0f, 0.1f, 10.0f, 10.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f },
    { /* AMZ fat */ 0.022f, 1.0f, 510.0f, 1.0f, 10.0f, 4.7f, 22.0f, 51.0f, 500.0f, 5.1e-05f, 1.0f, 0.22f, 10.0f, 0.22f, 0.22f, 1.0f, 0.0f, 1.0f, 1.0f, 100.0f, 510.0f, 0.1f, 510.0f, 0.1f, 10.0f, 10.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f },
    { /* Boutique */ 0.022f, 1.0f, 510.0f, 1.0f, 10.0f, 1.0f, 0.22f, 10.0f, 1000.0f, 5.1e-05f, 1.0f, 0.22f, 10.0f, 0.22f, 0.22f, 1.0f, 0.0f, 1.0f, 1.0f, 100.0f, 510.0f, 0.1f, 510.0f, 0.1f, 10.0f, 10.0f, 6.0f, 1.0f, 1.0f, 0.0f, 0.0f },
};
/* log2(e) / (n Vt), log2(Is), Is: silicon, germanium, red LED, Schottky, none, two silicon in series */
static const float ts_diodes[6][3] = {
    { 31.8551673f, -18.5981448f, 2.52e-06f },
    { 42.9309639f, -12.2877124f, 0.0002f },
    { 27.9051265f, -49.565887f, 1.2e-15f },
    { 53.1526219f, -16.1242136f, 1.4e-05f },
    { 1.0f, -120.0f, 0.0f },
    { 15.9275836f, -18.5981448f, 2.52e-06f },
};
/* slew V/ms, input range V, output swing from each rail V: JRC4558, MC1458, TL072, NE5532 */
static const float ts_amps[4][3] = {
    { 1000.0f, 0.0530516477f, 1.5f },
    { 500.0f, 0.0795774715f, 1.5f },
    { 13000.0f, 0.68967142f, 1.5f },
    { 9000.0f, 0.143239449f, 1.5f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#endif
