/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Does an effect burst by itself in the plugin's build? Every drive and booster (or the one named) plays guitar at three levels with settings by chance; a peak at the safety limit (8) or far above what the sound usually has, or no number, counts.
 * burst GUITAR.f32 CASES [KEY [KNOB VALUE]]      the guitar: 32 bit floats, one channel, 44.1 kHz (build/effects.py, guitar) */
#include <immintrin.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"
static uint32_t seed = 1; static float unit(void) { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.f; }
int main(int c, char **v)
{
    if (c < 3) return 2;
    _mm_setcsr(_mm_getcsr() | 0x8040); static float x[44100 * 60]; FILE *f = fopen(v[1], "rb"); if (!f) return 2; int n = (int)fread(x, 4, 44100 * 60, f) / BN, cases = atoi(v[2]), all = 0, bad = 0, fx = 0; fclose(f);
    for (int e = 0; e < NFX; e++) {
        const fx_t *t = FX + e; if (c > 3 ? strcmp(t->key, v[3]) != 0 : t->slot != 0 && t->slot != 2) continue; fx++;
        for (int i = 0; i < cases; i++) {
            void *in = t->make(); float p[BK] = { 0 }, y[2 * BN], key[2 * BN], top = 0; int nan = 0, when = 0; static int many[1024]; memset(many, 0, sizeof many); const float loud = i % 3 == 0 ? 1.f : i % 3 == 1 ? .25f : 3.f;
            for (int k = 0; k < t->nk; k++) { const bknob_t *q = t->k + k; float a = q->start; if (i && unit() < .5f && q->step > 0) a = fminf(q->hi, q->lo + q->step * roundf(unit() * (q->hi - q->lo) / q->step)); if (c > 5 && !strcmp(q->name, v[4])) a = (float)atof(v[5]); p[q->place] = a; }
            t->ctl(in, p, 500); t->ctl(in, p, 500);
            for (int b = 0; b < n; b++) { for (int j = 0; j < BN; j++) y[2 * j] = y[2 * j + 1] = key[2 * j] = key[2 * j + 1] = loud * x[b * BN + j]; t->proc(in, y, p, key, 1, 500); for (int j = 0; j < 2 * BN; j++) { if (!(fabsf(y[j]) < 1e9f)) nan = 1; else { if (fabsf(y[j]) > top) top = fabsf(y[j]), when = b; if (b > 70) many[(int)fminf(1023, fabsf(y[j]) * 100)]++; } } }
            t->drop(in); all++; int q = 1023; for (int s = 0; q > 0 && (s += many[q]) < (n - 70) * 2 * BN / 200; q--) ; float usual = q / 100.f;          /* what 995 of 1000 samples stay below */
            if (nan || top > 12 * usual + 1 || (top >= 7.99f && usual < 2)) { bad++; printf("BURST %s case %d peak %.2f, usual %.2f at %.2f s%s:", t->key, i, top, usual, when * BN / 44100.,  nan ? " not a number" : ""); for (int k = 0; k < t->nk; k++) printf(" %s=%g", t->k[k].name, p[t->k[k].place]); puts(""); }
        }
    }
    printf("%d effects, %d cases, %d s of guitar each: %d bursts\n%s\n", fx, all, n * BN / 44100, bad, bad || !fx ? "NOT OK" : "ALL OK"); return bad || !fx;
}
