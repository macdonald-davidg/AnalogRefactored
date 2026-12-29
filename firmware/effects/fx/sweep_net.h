/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */

/* loop at full Color, trimmer at 10k: 0.569, at 10 ohms: 9.222 */
/*x = a x + u, y = d u + c x */
static const float M_A[5] = { 0.827934316f, 0.879123799f, 0.967894786f, 0.998444206f, 0.991072759f };
static const float M_OV[5] = { 0.00443115858f, 0.0176975743f, 0.00293559493f, -0.000580438657f, 0.000575263056f };
static const float M_OL[5] = { 0.0446348148f, -0.00541199737f, -0.00698550661f, -9.71176524e-05f, -1.87521248e-05f };
static const float M_BV[5] = { 0.00606487339f, -0.0120292083f, 0.00621803852f, -0.000257737881f, 0.000322556681f };
static const float M_BL[5] = { 0.0610911336f, 0.0036785857f, -0.0147963702f, -4.31241056e-05f, -1.05145343e-05f };
static const float M_D[4] = { 0.0450427283f, 0.0674728347f, 0.000123937513f, 0.104289358f };        /* o from v, b; color from v, b */
