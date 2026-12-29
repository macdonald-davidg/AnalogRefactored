/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Values. */
#ifndef BLUES_PARTS_H
#define BLUES_PARTS_H
#define FS_KHZ 44.1f
#define N_VER 2
#define PW 0.002f
#define SI_IS 2e-11f
#define SI_BR 5.0f
#define BETA 14.0f
#define VTO -0.53f
#define BP 300.0f
#define BN 400.0f
#define VDROP 0.85f
#define D_IS 2.52e-06f
#define D_N 1.752f
enum { M_C2, M_C3, M_R7, M_C4, M_R8, M_C5, M_R12, M_C12, M_C8, M_R8B, M_C7, M_R7B, M_R13, M_C13B, M_R14, M_C6, M_R11, M_ND, M_C9, M_R15, M_C11, M_R18, M_C10, M_R19, M_CM2, M_R22, M_C13, M_C14, M_C15, M_C16, M_C18, M_R24, M_PD, M_N };
static const float blues_parts[N_VER][M_N] = {
    {  0.1f, 0.15f, 1.5f, 4.7e-05f, 22.0f, 4.7e-05f, 100.0f, 0.0f, 0.047f, 0.0f, 0.1f, 0.0f, 1000.0f, 0.0f, 15.0f, 0.00022f, 330.0f, 2.0f, 0.0022f, 1000.0f, 1.0f, 2.2f, 0.0001f, 33.0f, 0.0001f, 5.6f, 0.0068f, 0.0056f, 0.018f, 0.018f, 0.0022f, 6.8f, 250.0f },
    { /* Galaxie mod */ 0.01f, 0.039f, 10.0f, 0.0001f, 22.0f, 4.7e-05f, 0.0f, 0.022f, 0.0f, 100.0f, 0.0f, 10.0f, 0.0f, 0.0068f, 0.002f, 0.0f, 0.0f, 0.0f, 0.047f, 100.0f, 0.1f, 10.0f, 0.00022f, 33.0f, 0.0001f, 2.2f, 0.0068f, 0.0056f, 0.033f, 0.022f, 0.0f, 33.0f, 250.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#endif
