/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Values. */
#ifndef FUZZ_PARTS_H
#define FUZZ_PARTS_H
#define FS_KHZ 44.1f
#define FUZZ_OUT 2.0f
#define N_VER 6
#define PC1 0.01f
#define PC2 4.7f
#define PRB 100.0f
#define PRC 10.0f
#define PC3 0.1f
#define PH 65.0f
#define PL 0.2f
#define PCB 0.0001f
#define PW 0.002f
#define RAMP 1000.0f
#define VT 0.02585f
#define GE_IS 0.0055f
#define SI_IS 2e-11f
#define SI_BR 5.0f
#define GE_LIS -7.50635267f
#define SI_LIS -35.541209f
enum { M_SG, M_PRE, M_CIN, M_R1, M_R2, M_R3, M_RF, M_PF, M_CE, M_CO, M_PV, M_GE1, M_H1, M_L1, M_CB1, M_GE2, M_H2, M_L2, M_CB2, M_N };
static const float fuzz_parts[N_VER][M_N] = {
    {  -1.0f, 0.0f, 2.2f, 33.0f, 8.2f, 0.47f, 100.0f, 1.0f, 22.0f, 0.01f, 500.0f, 1.0f, 80.0f, 0.1f, 0.0001f, 1.0f, 125.0f, 0.1f, 0.0001f },
    {  1.0f, 0.0f, 2.2f, 33.0f, 8.2f, 0.33f, 100.0f, 1.0f, 22.0f, 0.01f, 500.0f, 0.0f, 250.0f, 0.0f, 4.5e-06f, 0.0f, 250.0f, 0.0f, 4.5e-06f },
    { /* Trimmed Ge */ -1.0f, 0.0f, 10.0f, 18.0f, 7.8f, 0.47f, 100.0f, 1.0f, 22.0f, 0.01f, 500.0f, 1.0f, 80.0f, 0.1f, 0.0001f, 1.0f, 125.0f, 0.1f, 0.0001f },
    { /* Hybrid */ -1.0f, 0.0f, 3.3f, 33.0f, 8.2f, 0.47f, 100.0f, 1.0f, 22.0f, 0.1f, 500.0f, 0.0f, 250.0f, 0.0f, 4.5e-06f, 1.0f, 125.0f, 0.1f, 0.0001f },
    { /* Bender Mk1.5 */ -1.0f, 0.0f, 4.7f, 47.0f, 8.2f, 0.47f, 100.0f, 1.0f, 4.7f, 0.01f, 100.0f, 1.0f, 65.0f, 0.125f, 0.0001f, 1.0f, 107.0f, 0.175f, 0.0001f },
    { /* Bender MkII */ -1.0f, 1.0f, 4.7f, 47.0f, 8.2f, 0.47f, 100.0f, 1.0f, 4.7f, 0.01f, 100.0f, 1.0f, 65.0f, 0.125f, 0.0001f, 1.0f, 107.0f, 0.175f, 0.0001f },
};
/* R, L, C, guitar pot */
static const float fuzz_pickups[3][4] = {
    { 1.0f, 0.0f, 0.0f, 250.0f },
    { 6.0f, 0.0025f, 0.0005f, 250.0f },
    { 8.0f, 0.0045f, 0.0005f, 500.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#endif
