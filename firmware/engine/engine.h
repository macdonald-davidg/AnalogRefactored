/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Our looper, drum machine and tuner: they take the place of three functions the audio interrupt (0x17000) calls, 64 frames at 44.1 kHz at a time, and keep to the firmware's own control bytes, so screens, footswitches, MIDI and editor work as before.
 * The same code runs on the PC (SIM) for the checks. Layout of the control bytes. */
#ifndef ENGINE_H
#define ENGINE_H
#include <stdint.h>
#define N 64
#define FS 44100.f
#ifdef SIM
extern uint8_t LOOP_CTL[256], DRUM_CTL[16], TUNE_OUT[32]; extern int16_t LOOP_MEM[]; extern uint8_t KIT[];
#else
#define LOOP_CTL ((volatile uint8_t *)0x20261ea8)
#define DRUM_CTL ((volatile uint8_t *)0x2025e1ac)
#define TUNE_OUT ((volatile uint8_t *)0x20261fa4)
#define LOOP_MEM ((int16_t *)0x803e8348)
#define KIT ((const uint8_t *)0x8003580c)
#endif
enum { MEM_SAMPLES = 0x792000 };
#define R8(p, o) (*(volatile uint8_t *)((p) + (o)))
#define R16(p, o) (*(volatile uint16_t *)((p) + (o)))
#define R32(p, o) (*(volatile int32_t *)((p) + (o)))
#define RF(p, o) (*(volatile float *)((p) + (o)))
int e_loop(float *in, float *out, int n, int after);                                          /* for 0x113d0 */
void e_drums(int32_t *out);                                                                  /* for 0x219ac: silence, the drums are mixed in stereo by e_loop */
void e_tuner(const float *in, int n, int ref);                                               /* for 0x3d68 */
void loop_step(int back);                                                                    /* undo (1), redo (0) */
int loop_layers(int *redo), loop_pending(void);                                              /* how many steps can be undone and redone; 1: waits for the beat to close */
typedef struct { float cents, hz; uint8_t ok, note, sharp, octave; } pitch_t; void tuner_now(pitch_t *p);
static inline float absf(float x) { return __builtin_fabsf(x); }
#endif
