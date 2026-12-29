/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*op-amp and transistor make the lamp's current; 220k back, 68k and, above half a volt, 10k with a
 * diode to ground: even at first, then ever steeper. The drawing's own notes: 5 V from top to bottom, trimmed until the wave's foot just clips; that is 0 to .55 V here. Musitronics' calibration sheet for the
 * Phasor II (read 2026-12-26): the other trimmer so that the highest notch stands 4 mm from the right edge of a picture from 20 Hz to 20 kHz: 15.2 kHz on a logarithmic scale, 3.73 times
 * the stages' corner, so that ends at 4065 Hz. With a photocell of 30k at 1 mA and 5k at 10 mA (data sheet of the VTL5C3, OUR CHOICE), that takes 8.1 mA and .575k
 * under the lamp; the real one can be .22 to 1.22k. 220k beside the cell, 6.8 nF. v: 0 dark .. .55 full sweep, volts. -> log2 of the corner in Hz */
INL float dual_lamp(float v)
{
    v = v < 0.0f ? 0.0f : v > 0.8f ? 0.8f : v;
    float d = (v - 0.45f) * 22.0f, i = d < -20.0f ? 0.0f : 0.0045454545f * LN2 * flog2(1.0f + dsp_exp2(1.44269504f * d));       /* mA through 10k and the diode */
    float mA = (v + 220.0f * (v * (1.0f / 68.0f) + i)) * (1.0f / 0.575f);
    return flog2(23405.1f * (0.0045454545f + (mA > 1e-4f ? 0.0333333f * dsp_exp2(0.778151f * flog2(mA)) : 0.0f)));
}
/* loop gain of the Feedback pot (10k) through rs into 4k7, counted twice by the amplifier */
INL float dual_feed(float f, float rs) { return 9.4f * f / (4.7f + rs + 10.0f * f * (1.0f - f)); }
