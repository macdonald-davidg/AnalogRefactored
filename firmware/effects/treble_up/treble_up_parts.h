/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Values. */
#ifndef RANGE_PARTS_H
#define RANGE_PARTS_H
#define FS_KHZ 44.1f
#define N_VER 4
#define PW 0.002f
#define GE_IS 0.0055f
#define SI_IS 2e-11f
#define SI_BR 5.0f
enum { M_SG, M_CIN, M_RT, M_RB, M_RE, M_CE, M_PC, M_CO, M_GE, M_H, M_LK, M_CCB, M_N };
static const float range_parts[N_VER][M_N] = {
    { /* Treble */ -1.0f, 0.0047f, 470.0f, 68.0f, 3.9f, 47.0f, 10.0f, 0.01f, 1.0f, 80.0f, 0.1f, 0.0001f },
    { /* Mid */ -1.0f, 0.0115f, 470.0f, 68.0f, 3.9f, 47.0f, 10.0f, 0.01f, 1.0f, 80.0f, 0.1f, 0.0001f },
    { /* Full */ -1.0f, 0.0267f, 470.0f, 68.0f, 3.9f, 47.0f, 10.0f, 0.01f, 1.0f, 80.0f, 0.1f, 0.0001f },
    { /* Silicon */ 1.0f, 0.0047f, 470.0f, 68.0f, 3.9f, 47.0f, 10.0f, 0.01f, 0.0f, 250.0f, 0.0f, 4.5e-06f },
};
/* R, L, C, guitar pot */
static const float pickups[3][4] = {
    { 1.0f, 0.0f, 0.0f, 250.0f },
    { 6.0f, 0.0025f, 0.0005f, 250.0f },
    { 8.0f, 0.0045f, 0.0005f, 500.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#endif
