/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What the C files written by firmware/circuits/kit.py need beyond net.h: more parts, and the functions its formulas may use. Our own code. */
#ifndef GP_KIT_H
#define GP_KIT_H
#include "net.h"

/* An op-amp that stops near its rails: ideal inside, and within some tens of mV of mid +- swing it needs a rapidly growing difference between
 * its inputs. The antiparallel pair serves as that law: its "current" is the input difference in V. mid: a node at the middle of the range. */
__attribute__((unused)) static void net_opsat(int p, int m, int o, int mid, float swing)
{
    int r = W.n;
    float h = swing * (1.0f / 55.0f);
    net_opamp(p, m, o);
    int k = net_port(CA, o, mid, fexp2(-55.0f * CLOG2E), CLOG2E / h);
    W.inj[r][k] += 1.0;
}

/* a resistor that moves while the pedal plays: g mS to begin with; afterwards the module writes s[stage].j.la[port] */
__attribute__((unused)) static void net_var(int a, int b, float g)
{
    int k = net_port(CV, a, b, g, 0.0f);
    net_put(a, k, -1.0);
    net_put(b, k, 1.0);
}

/* JFET or MOSFET with both of its regions: two half parabolas. pol 1 N-channel, -1 P-channel */
__attribute__((unused)) static void net_fet(int pol, int d, int g, int s, float beta, float vto)
{
    double o = pol;
    int k = net_port(CF, pol > 0 ? g : s, pol > 0 ? s : g, beta, -vto);
    net_port(CF, pol > 0 ? g : d, pol > 0 ? d : g, beta, -vto);
    net_put(d, k, -o);
    net_put(s, k, o);
    net_put(d, k + 1, o);
    net_put(s, k + 1, -o);
}

/* a transistor's base-emitter port; alone it is a transistor that never saturates */
__attribute__((unused)) static void net_bjta(int pol, int c, int b, int e, float is, float bf)
{
    double f = pol / (double)bf, o = pol;
    int k = net_port(CJ, pol > 0 ? b : e, pol > 0 ? e : b, is, CKT);
    W.be[k] = 1;
    net_put(b, k, -f);
    net_put(c, k, -o);
    net_put(e, k, o + f);
}

/* the same transistor's collector junction; the generator puts these ports last */
__attribute__((unused)) static void net_bjtc(int pol, int c, int b, int e, float is, float br)
{
    double r = pol / (double)br, o = pol;
    int k = net_port(CJ, pol > 0 ? b : c, pol > 0 ? c : b, is, CKT);
    net_put(b, k, -r);
    net_put(c, k, o + r);
    net_put(e, k, -o);
}

INL float k_lin(float k) { return clampf(k, 0.0f, 100.0f) * 0.01f; }
__attribute__((noinline, unused, optimize("Os"))) static float k_alog(float k) { return taper_log(k); }
INL float k_rlog(float k) { return 1.0f - k_alog(100.0f - k); }
INL float k_pw153(float x) { return fexp2(1.53f * clog2(x)); }
INL float k_powb(float b, float x) { return fexp2(x * clog2(b)); }
INL float k_powm(float x) { return fexp2(-0.8f * clog2(x)); }
INL float k_min(float a, float b) { return a < b ? a : b; }
INL float k_max(float a, float b) { return a > b ? a : b; }
INL float k_ifgt(float a, float b, float x, float y) { return a > b ? x : y; }
INL float k_par(float a, float b) { return a > 0.0f ? (b > 0.0f ? a * b / (a + b) : a) : b; }       /* two resistors in parallel; 0: absent */
#endif
