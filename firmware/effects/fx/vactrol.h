/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Light couplers after PerkinElmer's data sheet (page 45 and 46: resistance against current, switching on and off), fitted by us. L is the light the cell has taken up, in mA of steady current.
 * Resistance in kOhm: VTL5C3 45 L^-1.65 + 3 L^-.3 (1 M at .15 mA, 48k at 1, 2.5k at 10); VTL5C4 .06 + 1.15 L^-1.45 (10k at .22 mA, 1.2k at 1, .1k at 10)
 * It fills at 120 and 75 a second; it empties at 3 + 88 L and 2.7 + 9.5 L a second: quickly at first, then ever slower. */
INL float vac_step(float l, float i, int four, float dt)
{
    float r = i > l ? (four ? 75.0f : 120.0f) : four ? MA(9.5f, l, 2.7f) : MA(88.0f, l, 3.0f), k = r * dt;
    return MA(k / (1.0f + k), i - l, l);
}
INL float vac_k(float l, int four)
{
    float g = flog2(l + 1e-4f);
    return four ? MA(1.15f, dsp_exp2(-1.45f * g), 0.06f) : MA(45.0f, dsp_exp2(-1.65f * g), 3.0f * dsp_exp2(-0.3f * g));
}
