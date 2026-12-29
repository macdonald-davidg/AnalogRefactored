/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What the pedal's program shares: its state (state.h) and what it asks of the chip's side */
#ifndef CORE_H
#define CORE_H
#include <stdint.h>
#include "../ui/fw.h"
#include "state.h"
enum { PRE, WAH, OD, AMP, GATE, CAB, EQ, MOD, DLY, RVB, VOL, SLOTS, KNOBS = S_KNOBS, NONE = -1 };

/* ---- V: a function called at its old address; none is left since r16 ---- */
#define V(name, ret, args, addr) static ret (*const name) args __attribute__((unused)) = (ret (*) args)((addr) | 1)

void *memcpy(void *, const void *, __SIZE_TYPE__); void *memset(void *, int, __SIZE_TYPE__);
static inline int lim(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline float limf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static void tell(int kind, int what, int v) { uint16_t m[4] = { (uint16_t)kind, 4, (uint16_t)what, (uint16_t)v }; editor_tell(m, 8, 0x12); }        /* a change, to the editor on the computer */
static int copy(char *to, const char *s, int len) { int i = 0; if (len <= 0) return 0; for (; i < len - 1 && s[i]; i++) to[i] = s[i]; to[i] = 0; return 0; }
#endif
