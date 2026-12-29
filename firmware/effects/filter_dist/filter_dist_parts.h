/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Values. */
#ifndef FLD_PARTS_H
#define FLD_PARTS_H
#define FS_KHZ 44.1f
#define FLD_OUT 4.0f
#define N_VER 7
enum { M_C1, M_R1, M_R2, M_C2, M_PDIST, M_C3, M_R4, M_C5, M_R5, M_C6, M_R6, M_C7, M_PFILT, M_R8, M_C8, M_C9, M_R9, M_R10, M_C10, M_RL, M_DP, M_DN, M_AMP, M_IDSS, M_VP, M_BUF, M_N };
static const float fld_parts[N_VER][M_N] = {
    {  0.022f, 1000.0f, 0.3f, 0.001f, 150.0f, 0.0001f, 0.56f, 4.7f, 0.047f, 2.2f, 1.0f, 4.7f, 100.0f, 1.5f, 0.0033f, 0.022f, 1000.0f, 1.0f, 10.0f, 10.0f, 1.0f, 1.0f, 1.0f, 4.0f, 1.7f, 1.0f },
    {  0.022f, 1000.0f, 1.0f, 0.001f, 100.0f, 0.0001f, 0.56f, 4.7f, 0.047f, 4.7f, 1.0f, 4.7f, 100.0f, 1.5f, 0.0033f, 0.022f, 1000.0f, 10.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 6.0f, 3.5f, 0.0f },
    { /* White Face */ 0.022f, 1000.0f, 1.0f, 0.001f, 100.0f, 0.0001f, 0.56f, 4.7f, 0.047f, 2.2f, 1.0f, 4.7f, 100.0f, 1.5f, 0.0033f, 0.022f, 1000.0f, 10.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 6.0f, 3.5f, 0.0f },
    {  0.022f, 220.0f, 1.0f, 0.001f, 100.0f, 0.0001f, 0.56f, 4.7f, 0.047f, 2.2f, 1.0f, 4.7f, 100.0f, 1.5f, 0.0033f, 0.022f, 100.0f, 10.0f, 10.0f, 10.0f, 1.0f, 1.0f, 1.0f, 6.0f, 3.5f, 0.0f },
    {  0.022f, 220.0f, 1.0f, 0.001f, 100.0f, 0.0001f, 0.56f, 4.7f, 0.047f, 2.2f, 1.0f, 4.7f, 100.0f, 1.5f, 0.0033f, 0.022f, 100.0f, 10.0f, 10.0f, 10.0f, 3.0f, 3.0f, 1.0f, 6.0f, 3.5f, 0.0f },
    {  0.022f, 220.0f, 1.0f, 0.001f, 100.0f, 0.0001f, 0.56f, 4.7f, 0.047f, 2.2f, 1.0f, 4.7f, 100.0f, 1.5f, 0.0033f, 0.022f, 100.0f, 10.0f, 10.0f, 10.0f, 2.0f, 2.0f, 2.0f, 6.0f, 3.5f, 0.0f },
    {  0.022f, 220.0f, 1.0f, 0.001f, 100.0f, 0.0001f, 0.56f, 4.7f, 0.047f, 2.2f, 1.0f, 4.7f, 100.0f, 1.5f, 0.0033f, 0.022f, 100.0f, 10.0f, 10.0f, 10.0f, 1.0f, 1.0f, 2.0f, 6.0f, 3.5f, 0.0f },
};
/* log2(e) / (n Vt), log2(Is), Is: silicon, germanium, red LED, Schottky, none */
static const float fld_diodes[5][3] = {
    { 31.8551673f, -18.5981448f, 2.52e-06f },
    { 42.9309639f, -12.2877124f, 0.0002f },
    { 27.9051265f, -49.565887f, 1.2e-15f },
    { 53.1526219f, -16.1242136f, 1.4e-05f },
    { 1.0f, -120.0f, 0.0f },
};
/* slew V/ms, input range V, output swing from each rail V: LM308, OP07, 741, TL071 */
static const float fld_amps[4][3] = {
    { 200.0f, 0.0517f, 1.0f },
    { 300.0f, 0.0795774715f, 2.2f },
    { 500.0f, 0.0795774715f, 1.5f },
    { 13000.0f, 0.68967142f, 1.5f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#endif
