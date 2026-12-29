/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A pedalboard: any number of our effects, one behind the other, in any order. The effects are the pedal's own C files, each use with memory of its own (build.py).
 * Inside it runs at 44.1 kHz in blocks of 64, as the pedal; outside at any rate and block size. One thread plays (board_process), any other edits; the playing one never waits. */
#ifndef BOARD_H
#define BOARD_H
#include <stdint.h>
#include <stddef.h>
enum { BN = 64, BK = 15, BMAX = 64 };                                    /* samples of a block; knobs of an effect; effects on a board */
typedef struct { const char *name; float lo, hi, step, start; uint8_t place, pair, part; const char *fmt; const char *const *list; int nlist; } bknob_t;      /* pair 1t: note values when knob t is on, 2t: the Sync of knob t */
typedef struct fx fx_t;
struct fx {
    uint32_t id; const char *key, *name; int slot, nk; const bknob_t *k;
    void *(*make)(void); void (*drop)(void *); void (*ctl)(void *, const float *p, uint32_t word); void (*proc)(void *, float *lr, const float *p, const float *key, int on, uint32_t beat);
    uint32_t (*room)(void *, uint32_t bytes);                            /* more memory inside: its address there */
    char *(*mem)(void *); uint32_t (*sym)(void *, int n);                /* the memory; where its n-th outside pointer lies */
};
extern const fx_t FX[]; extern const int NFX; extern const unsigned char CABS_[], CAPS_[]; extern const unsigned CABS_N, CAPS_N;
extern const char *const CABNAME[70], *const CAPNAME[]; extern const int NCAP;

typedef struct board board_t;
board_t *board_new(void); void board_free(board_t *);
void board_start(board_t *, double rate);                                /* before playing, not while playing */
void board_reset(board_t *);                                             /* the playing thread, between two calls of board_process: every effect and buffer as at the start; waits for nobody */
double board_rate(const board_t *);
int board_latency(const board_t *);                                      /* samples at the rate given */
void board_process(board_t *, const float *const *in, int nin, float *const *out, int nout, int n, double bpm);          /* the playing thread; in and out may be the same */
/* editing: -1 or 0 when it is not possible. A use has a number of its own (uid) that never changes */
int board_count(board_t *); int board_uid(board_t *, int at); uint32_t board_id(board_t *, int uid);
int board_add(board_t *, uint32_t id, int at); int board_drop(board_t *, int uid); int board_move(board_t *, int uid, int to); int board_change(board_t *, int uid, uint32_t id);
int board_set(board_t *, int uid, int place, float v); float board_get(board_t *, int uid, int place); int board_on(board_t *, int uid, int on);
int board_file(board_t *, int uid, const char *name, const void *data, size_t n);                          /* a capture (OCP1, OA21) for the capture amp, or an impulse response (OCB1) for a cabinet */
enum { M_IN, M_OUT, M_MODE, M_N };                                       /* input and output level in dB; which input: 0 both added, 1 left, 2 right, 3 stereo */
int board_main(board_t *, int what, float v); float board_main_get(board_t *, int what);
/* 128 numbers the host can automate, each on one knob, or on an effect's switch (place 15) */
enum { AUTO = 128 };
int board_auto(board_t *, int n, int uid, int place); int board_auto_of(board_t *, int n, int *uid, int *place); int board_auto_find(board_t *, int uid, int place);
void board_auto_put(board_t *, int n, float x); float board_auto_get(board_t *, int n);                   /* 0..1; put may come from the playing thread */
void board_auto_text(board_t *, int n, float x, char *to, int len, int name);
char *board_text(board_t *); int board_load(board_t *, const char *text, size_t n);                        /* everything as text, freed with free(); 0 when it was read */
unsigned board_changes(board_t *);                                       /* counts up when a board changed other than by one knob; for the window */
unsigned board_turned(board_t *);                                        /* the same for knobs turned by the host */
typedef struct { float in, out, cpu; int over, dead; } bmeter_t; void board_meter(board_t *, bmeter_t *);  /* highest since it was last asked for; cpu in per cent of the time there was; dead: effects that failed and are passed by */
const fx_t *fx_find(uint32_t id);
/* Side by side: three marks in the chain. SPLIT opens: what arrives goes into every lane; NEXT ends a lane and begins another; MIX ends the last and adds them up. NEXT and MIX carry the Level, Pan and Flip of the lane they end; switched off,
 * that lane is silent. A lane may be empty: the sound as it came. Marks may stand inside a lane. A mark without its partner does no harm: a lane that is never closed ends with the chain, a NEXT or MIX that nothing opened is passed by. */
enum { SPLIT = 0x02000001, NEXT = 0x02000002, MIX = 0x02000003 };
#endif
