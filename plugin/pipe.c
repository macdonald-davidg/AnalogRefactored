/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The board at the other end of the page's messages, for tests without a host (ui_test.mjs): one message a line, \n inside written as \x01. "~play N" plays N blocks of a tone, "~news" asks plug_news, "~auto N X" is the host turning a knob. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plug.h"
static char L[1 << 22]; static int turned; static void turn(plug_t *p, int n, int what, float x) { (void)p; (void)x; turned = turned * 10 + what + 1; (void)n; }
int main(void)
{
    plug_t p; plug_init(&p); p.turn = turn; board_start(p.b, 48000); static float a[512], b[512]; int at = 0; puts("ready"); fflush(stdout);
    while (fgets(L, sizeof L, stdin)) {
        size_t n = strlen(L); if (n && L[n - 1] == '\n') L[--n] = 0; for (char *c = L; *c; c++) if (*c == 1) *c = '\n'; char *r = 0; char o[80];
        if (!strncmp(L, "~play ", 6)) { float top = 0; for (int k = atoi(L + 6); k > 0; k--) { for (int i = 0; i < 512; i++) a[i] = .3f * sinf(6.2831853f * 220 * (float)(at++ % 48000) / 48000); const float *in[2] = { a, a }; float *out[2] = { b, b }; board_process(p.b, in, 2, out, 1, 512, 120); for (int i = 0; i < 512; i++) top = fmaxf(top, fabsf(b[i])); } snprintf(o, sizeof o, "%.5f", (double)top); puts(o); fflush(stdout); continue; }
        if (!strcmp(L, "~turned")) { printf("%d\n", turned); turned = 0; fflush(stdout); continue; } if (!strncmp(L, "~auto ", 6)) { int k; float x; sscanf(L + 6, "%d %f", &k, &x); board_auto_put(p.b, k, x); puts(""); fflush(stdout); continue; }
        r = !strcmp(L, "~news") ? plug_news(&p) : plug_message(&p, L, n); if (r) for (char *c = r; *c; c++) if (*c == '\n') *c = 1; puts(r ? r : ""); fflush(stdout); free(r);
    }
    plug_end(&p); return 0;
}
