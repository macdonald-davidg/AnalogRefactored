/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Twice the rate and back: half-band filter of two chains of two all-passes. up: y[0] = half_(hb_b, a, x), y[1] = half_(hb_b + 1, b, x); down: half of (half_(hb_b, c, y[1]) + half_(hb_b + 1, d, y[0])) */
#include "stage_hb.h"
INL float half_(const float *restrict a, float *restrict z, float x)
{
    float y = MA(a[0], x - z[1], z[0]), w = MA(a[2], y - z[2], z[1]);
    z[0] = x, z[1] = y, z[2] = w;
    return w;
}
