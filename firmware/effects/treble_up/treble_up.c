/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Treble Up. Our own code.
 *
 * Circuit and part values: range_parts.h is generated from it. Solver: ../sdk/circuit.h.
 * Knobs (DSP index order): Boost 0..100; Version 0 Treble (the original), 1 Mid, 2 Full, 3 Silicon; Guitar and Pickup as in Round Fuzz; then
 * part values, 0 = as the version has it: In nF, Out nF, Emit k, Emit uF, Base k, hFE, Leak uA, C-B pF, Supply V, Load k (what follows).
 * 2x oversampling: it clips softly. PNP computed as NPN with the signal turned over. Units: V, mA, kOhm, uF, kH, ms. */
#include "treble_up_parts.h"

#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_BOOST, P_VER, P_GTR, P_PU, P_CIN, P_CO, P_RE, P_CE, P_RB, P_H, P_LEAK, P_CCB, P_VCC, P_LOAD };
enum { GND, IN, T0, TP, Q, B, E, C, W, O };
#define CK amp
#define CN 9
#define CM 6
#define CP 2
#define CTYPE { CJ, CJ }
#include "../sdk/circuit.h"

static struct { amp_t c; int ver; } S;
__attribute__((used)) const uint16_t range_layout[4] = { sizeof(S), offsetof(__typeof__(S), c.x), 6, OS_LOG2 };

static void design(const float *p, int full);
static void run(float *x, int n);
#include "../sdk/pedal.h"

static void design(const float *p, int full)
{
    int ver = pick(p[P_VER], N_VER), pu = pick(p[P_PU], 3);
    float r[M_N], vcc = 9.0f, load = 1000.0f;
    for (int i = 0; i < M_N; i++)
        r[i] = range_parts[ver][i];
    popt(p[P_CIN], 0.1f, 10000.0f, 1e-3f, &r[M_CIN]);
    popt(p[P_CO], 0.1f, 10000.0f, 1e-3f, &r[M_CO]);
    popt(p[P_RE], 0.1f, 100.0f, 1.0f, &r[M_RE]);
    popt(p[P_CE], 0.1f, 1000.0f, 1.0f, &r[M_CE]);
    popt(p[P_RB], 5.0f, 1000.0f, 1.0f, &r[M_RB]);
    popt(p[P_H], 10.0f, 1000.0f, 1.0f, &r[M_H]);
    popt(p[P_LEAK], 1.0f, 1000.0f, 1e-3f, &r[M_LK]);
    popt(p[P_CCB], 1.0f, 5000.0f, 1e-6f, &r[M_CCB]);
    popt(p[P_VCC], 3.0f, 18.0f, 1.0f, &vcc);
    popt(p[P_LOAD], 1.0f, 10000.0f, 1.0f, &load);
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    float is = SI_IS, br = SI_BR;
    if (r[M_GE] > 0.0f) {
        float d = r[M_LK] - GE_IS;
        is = GE_IS;
        br = (r[M_H] + 1.0f) * GE_IS / (d > 0.05f * GE_IS ? d : 0.05f * GE_IS);
    }
    const float *q = pickups[pu];
    float x = cmax(taper_log(p[P_GTR]), 1e-3f), x2 = x * x, b = taper_log(p[P_BOOST]);
    amp_t *c = &S.c;
    amp_begin(c, 2.0 * 44.1 * (1 << OS_LOG2), 9);
    /* the guitar: its impedance seen from the volume pot's wiper, as in fuzz.c */
    amp_in(c, IN, r[M_SG] * x, 1e-6f);
    amp_res(c, IN, T0, q[0] * x2);
    amp_ind(c, 0, T0, TP, q[1] > 0.0f ? q[1] * x2 : 1e-9f);
    amp_cap(c, 1, IN, TP, q[2] / x2);
    amp_res(c, IN, TP, q[1] > 0.0f ? q[3] * x2 : 0.0f);
    amp_res(c, TP, Q, cmax(x * (1.0f - x) * q[3], 1e-6f));
    amp_cap(c, 2, Q, B, r[M_CIN]);
    amp_rail(c, B, vcc, r[M_RT]);
    amp_res(c, B, GND, r[M_RB]);
    amp_res(c, E, GND, r[M_RE]);
    amp_cap(c, 3, E, GND, r[M_CE]);
    amp_cap(c, 4, B, C, r[M_CCB]);
    amp_bjt(c, 0, C, B, E, is, r[M_H], br);
    amp_res(c, C, W, pot(r[M_PC] * (1.0f - b)));
    amp_rail(c, W, vcc, pot(r[M_PC] * b));
    amp_cap(c, 5, W, O, r[M_CO]);
    amp_res(c, O, GND, load);
    amp_finish(c, O, r[M_SG], full);
}

static __attribute__((noinline)) void run(float *x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = amp_step(&S.c, x[i]);
}
