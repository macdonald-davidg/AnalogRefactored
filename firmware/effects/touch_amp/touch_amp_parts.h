/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Values. */
#ifndef BB_PARTS_H
#define BB_PARTS_H
#define FS_KHZ 44.1f
#define BB_OUT 5.0f
#define N_VER 7
#define PG 100.0f
#define PT 25.0f
#define PV 100.0f
#define R1 1000.0f
#define RWIP 0.01f
#define RAMP 1000.0f
#define RX1 100.0f
#define RX2 68.0f
#define RX3 1000.0f
#define RX4 22.0f
#define RX5 12.0f
#define CX2 0.1f
#define CX3 10.0f
#define CX4 2.2f
#define IDSS 3.0f
#define VP 3.06f
enum { M_C1, M_R2, M_R3, M_C3, M_C4, M_C2, M_RMIN, M_RP, M_R4, M_C5, M_R5, M_CF, M_R6, M_R7, M_C6, M_R8, M_C7, M_JF, M_RX6, M_CO, M_RO, M_DS, M_DH, M_AMP, M_N };
static const float bb_parts[N_VER][M_N] = {
    {  0.047f, 4.7f, 3.3f, 0.01f, 0.01f, 4.7e-05f, 0.0f, 0.0f, 10.0f, 0.1f, 220.0f, 0.0f, 6.8f, 1.0f, 0.01f, 6.8f, 0.01f, 1.0f, 12.0f, 0.1f, 1500.0f, 6.0f, 5.0f, 1.0f },
    { /* MG boost */ 0.047f, 4.7f, 3.3f, 0.01f, 0.01f, 4.7e-05f, 0.0f, 0.0f, 10.0f, 0.1f, 220.0f, 0.0f, 6.8f, 1.0f, 0.01f, 6.8f, 0.01f, 1.0f, 4.5f, 0.1f, 1500.0f, 6.0f, 5.0f, 1.0f },
    { /* BB early */ 0.01f, 27.0f, 33.0f, 0.01f, 0.01f, 4.7e-05f, 0.0f, 0.0f, 10.0f, 0.1f, 220.0f, 0.0f, 6.8f, 1.0f, 0.01f, 6.8f, 0.01f, 0.0f, 12.0f, 0.1f, 1500.0f, 6.0f, 5.0f, 1.0f },
    { /* BB late */ 0.01f, 4.7f, 3.3f, 0.01f, 0.01f, 4.7e-05f, 0.0f, 0.0f, 10.0f, 0.1f, 220.0f, 0.0f, 6.8f, 1.0f, 0.01f, 6.8f, 0.01f, 0.0f, 12.0f, 0.1f, 1500.0f, 6.0f, 5.0f, 1.0f },
    {  0.022f, 27.0f, 33.0f, 0.01f, 0.01f, 0.0001f, 0.99009901f, 0.0f, 10.0f, 0.1f, 220.0f, 0.0f, 6.8f, 1.0f, 0.01f, 6.8f, 0.01f, 0.0f, 12.0f, 2.0f, 1000.0f, 7.0f, 5.0f, 2.0f },
    { /* KoT high gain */ 0.022f, 27.0f, 33.0f, 0.01f, 0.01f, 0.0001f, 100.0f, 0.0f, 10.0f, 0.1f, 220.0f, 0.0f, 6.8f, 1.0f, 0.01f, 6.8f, 0.01f, 0.0f, 12.0f, 2.0f, 1000.0f, 7.0f, 5.0f, 2.0f },
    {  0.022f, 27.0f, 33.0f, 0.01f, 0.01f, 0.0001f, 10.0f, 100.0f, 10.0f, 0.1f, 220.0f, 0.0f, 6.8f, 1.0f, 0.01f, 6.8f, 0.01f, 0.0f, 12.0f, 2.0f, 1000.0f, 7.0f, 5.0f, 2.0f },
};
/* log2(e) / (n Vt), log2(Is), Is: silicon, germanium, red LED, Schottky, none, two silicon, two MA856 in series */
static const float bb_diodes[7][3] = {
    { 31.8551673f, -18.5981448f, 2.52e-06f },
    { 42.9309639f, -12.2877124f, 0.0002f },
    { 27.9051265f, -49.565887f, 1.2e-15f },
    { 53.1526219f, -16.1242136f, 1.4e-05f },
    { 1.0f, -120.0f, 0.0f },
    { 15.9275836f, -18.5981448f, 2.52e-06f },
    { 15.9275836f, -22.4207649f, 1.78105462e-07f },
};
/* slew V/ms, input range V, output swing from each rail V: TL072, JRC4580 */
static const float bb_amps[2][3] = {
    { 13000.0f, 0.68967142f, 1.5f },
    { 5000.0f, 0.0530516477f, 1.5f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#endif
