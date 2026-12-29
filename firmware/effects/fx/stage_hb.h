/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Half-band filters of stage.c (sus_gen.halfband: 4 sections, width 0.040; 2 sections, width 0.140). */
#define HB_A 4
static const float hb_a[8] = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_B 2
static const float hb_b[4] = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
