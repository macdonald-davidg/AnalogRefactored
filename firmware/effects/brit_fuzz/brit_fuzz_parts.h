/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Values. */
#ifndef BRF_PARTS_H
#define BRF_PARTS_H
#define FS_KHZ 44.1f
#define N_VER 5
#define CCB 0.0001f
#define PW 0.002f
#define RAMP 1000.0f
#define VT 0.02585f
#define GE_IS 0.0055f
#define GE_LIS -7.50635267f
#define DIO_IS 0.0015f
#define DIO_L -9.38082178f
#define DIO_N 1.5f
enum { M_K3, M_CIN, M_RB1, M_RT1, M_RE1, M_CK1, M_RT2, M_RA, M_RP, M_PA, M_RC2, M_CK2, M_PF, M_RB3, M_RC3, M_RS, M_RG, M_CT, M_CO, M_RO, M_RW, M_RL, M_PV, M_CF, M_H1, M_L1, M_H2, M_L2, M_H3, M_L3, M_OUT, M_N };
static const float brf_parts[N_VER][M_N] = {
    { /* MkI */ 0.0f, 0.01f, 1000.0f, 0.0f, 8.2f, 25.0f, 470.0f, 1.8f, 0.0f, 50.0f, 2.2f, 0.1f, 0.0f, 8.2f, 15.0f, 0.0f, 0.0f, 0.0f, 0.1f, 47.0f, 2200.0f, 0.0f, 500.0f, 0.0f, 70.0f, 0.2f, 70.0f, 0.125f, 70.0f, 0.2f, 0.7f },
    { /* Zonk */ 0.0f, 0.01f, 1000.0f, 0.0f, 4.7f, 25.0f, 220.0f, 2.2f, 33.0f, 25.0f, 3.3f, 1.0f, 0.0f, 15.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.047f, 56.0f, 1800.0f, 0.0f, 500.0f, 0.0f, 70.0f, 0.2f, 70.0f, 0.125f, 70.0f, 0.2f, 0.55f },
    { /* MkIII */ 1.0f, 0.1f, 47.0f, 220.0f, 10.0f, 10.0f, 0.0f, 3.3f, 0.0f, 100.0f, 10.0f, 0.22f, 100.0f, 0.0f, 18.0f, 10.0f, 10.0f, 0.1f, 0.0022f, 10.0f, 220.0f, 0.0f, 100.0f, 0.00022f, 75.0f, 0.05f, 75.0f, 0.05f, 105.0f, 0.2f, 5.0f },
    {  1.0f, 0.1f, 100.0f, 680.0f, 10.0f, 6.4f, 0.0f, 3.3f, 0.0f, 100.0f, 10.0f, 0.22f, 100.0f, 0.0f, 18.0f, 10.0f, 10.0f, 0.1f, 0.002f, 10.0f, 220.0f, 0.0f, 100.0f, 0.00022f, 75.0f, 0.05f, 75.0f, 0.05f, 105.0f, 0.2f, 5.0f },
    { /* Park Fuzz */ 1.0f, 0.1f, 100.0f, 680.0f, 10.0f, 25.0f, 0.0f, 3.3f, 0.0f, 100.0f, 10.0f, 0.22f, 100.0f, 0.0f, 18.0f, 10.0f, 10.0f, 0.1f, 0.0022f, 10.0f, 470.0f, 0.0f, 100.0f, 0.0002f, 75.0f, 0.05f, 75.0f, 0.05f, 105.0f, 0.2f, 8.0f },
};
/* R, L, C, guitar pot */
static const float brf_pickups[3][4] = {
    { 1.0f, 0.0f, 0.0f, 250.0f },
    { 6.0f, 0.0025f, 0.0005f, 250.0f },
    { 8.0f, 0.0045f, 0.0005f, 500.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#endif
