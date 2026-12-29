/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What the screens use of the pedal's firmware (GP-200 V1.8.2). On the pedal these are calls to fixed addresses; in the simulator fw_sim.c provides them.
 * Addresses and meaning. */
#ifndef FW_H
#define FW_H
#include <stdint.h>
typedef struct { uint8_t type, idx; uint16_t act; int32_t val; } ev_t;                       /* the firmware's event */
typedef int (*handler_t)(uint8_t *ctx, const ev_t *e);                                      /* 0: done; else the global table gets it too */
typedef struct { uint32_t key; handler_t fn; } bind_t;
enum { SC_HOME = 1, SC_EDIT = 2, SC_MOVE = 3, SC_SAVE = 6, SC_TUNER = 9, SC_BANK = 0x10, SC_OVER = 0x11 };
/* colours of the lamps, for footswitches (engine/actions.c) and the same on the display (ui.c): 1 red, 2 green, 4 blue and their sums. By block; by footswitch function. A CTRL switch that is on shows the first block it switches */
__attribute__((unused)) static const uint8_t LAMP_BLOCK[11] = { 1, 7, 2, 2, 1, 2, 1, 4, 5, 6, 1 }, LAMP_FOOT[34] = { 0, 3, 3, 3, 3, 5, 4, 2, 4, 1, 1, 7, 7, 6, 6, 6, 6, 1, 4, 4, 2, 7, 3, 3, 3, 3, 3, 4, 3, 3, 3, 3, 3, 3 };
#define W 480
#define HGT 272
#ifdef SIM
#define API(r, n, a, addr) r n a;
#else
#define API(r, n, a, addr) static r (*const n) a __attribute__((unused)) = (r (*) a)((addr) | 1);
#endif
#ifdef __arm__
#define OWN(r, n, a, addr) __attribute__((noipa)) r n a;                              /* noipa: always called as it stands, so that the checks can listen at it */
#else
#define OWN(r, n, a, addr) r n a;
#endif
#include "fw_api.h"
#undef API
#undef OWN
#ifdef SIM
extern uint32_t FB[2][W * HGT]; extern float sim_load; extern uint8_t sim_ctx[256];
#define FBUF(i) FB[i]
extern uint8_t sim_library[];
#define LIBRARY sim_library
extern float sim_peak; static inline float level_take(void) { return sim_peak; } static inline int over_take(void) { return sim_peak >= 1; } static inline float input_take(int *over) { *over = 0; return sim_peak * .5f; } static inline int peak_take(int s) { return s == 2 ? 88 : 0; }
static inline float cpu_now(void) { return sim_load; }
static inline float cpu_top(int anew) { static float t; if (anew || sim_load > t) t = sim_load; return t; }
#else
float input_take(int *over); int peak_take(int slot); extern volatile float e_peak; extern volatile uint8_t e_over; static inline int over_take(void) { int v = e_over; e_over = 0; return v; } static inline float level_take(void) { float v = e_peak; e_peak = 0; return v; }          /* engine/frame.c */
#define LIBRARY ((const uint8_t *)0x813ba000u)                                               /* the effect library as the firmware keeps it in memory; its length at +12 */
#define FBUF(i) ((uint32_t *)(0x81f00000u + (i) * 0x7f800u))
static inline float cpu_now(void) { return *(volatile float *)0x2025f360 * (100.0f / 1.45125f); }  /* ms of the last audio block */
static inline float cpu_top(int anew) { volatile float *m = (volatile float *)0x2025f368; if (anew) *m = 0; return *m * (100.0f / 1.45125f); }          /* the longest since it was last set back (engine/frame.c) */
#endif
#endif
