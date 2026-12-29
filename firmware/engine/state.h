/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Where the pedal's state lies in memory (0x2025f370) and what each byte of it is; nothing else, so that the audio side can read it too. Layout: kept as it was, because the flash
 * holds the first two parts (settings, patch) and the editor's protocol reads them. */
#ifndef STATE_H
#define STATE_H
#include <stdint.h>
enum { S_BLOCKS = 11, S_KNOBS = 15 };                                                        /* places of the chain, knobs of each */
typedef struct { int8_t slot, knob; uint8_t pad[2]; float lo, hi; } foot_t;                  /* what a pedal moves, from heel to toe */
typedef struct {
    uint16_t magic, version, x, size, psize, y, patch; uint8_t pad0[2], mute_moving, auto_cab, lang, pad4, view, bright; uint16_t sleep; int8_t in_level; uint8_t in_type, no_cab[2]; int8_t rec, mon; uint8_t aux_usb, rec_wet[2];
    int8_t jack[2], foot2[8]; uint8_t bank_direct, foot_mode; int8_t foot[3][20]; uint8_t pad1[17]; int16_t toe[2], heel[2], strong[2]; int8_t curve; uint8_t pad2; int16_t midi_ch[4]; uint8_t midi_src, clk_src, clk_out, geq_on; float geq[32];
    uint8_t rec_vol, play_vol; int8_t post; uint8_t stereo, sync, autorec, tuner_mode, pad3; uint16_t ref; int16_t genre, style; uint16_t drum_bpm; uint8_t follow, drum_vol, names[200], msg[30][3], usb_mode, ours[3];
} settings_t;
typedef struct {
    uint16_t magic, version, x, size, number; char name[20]; uint8_t vol; int8_t pan; uint16_t bpm, pad0; uint32_t on; uint8_t order[S_BLOCKS], pad1; uint32_t id[S_BLOCKS]; float knob[S_BLOCKS][S_KNOBS]; uint8_t loop_pos[2], loop_level[2], loop_mode;
    int8_t quick_slot[3], quick_knob[3]; uint8_t page; foot_t foot[3][3]; uint8_t ctrl_on[8]; uint32_t ctrl[8]; uint8_t rest[60];
} patch_t;
typedef struct {
    settings_t s; patch_t p; int16_t record[256];                                             /* record[n]: where patch n lies in the flash */
    uint8_t now[S_BLOCKS], pad0; uint32_t length; volatile uint32_t on; volatile uint8_t order[S_BLOCKS]; uint8_t loaded[S_BLOCKS], pad1[2]; volatile float knob[S_BLOCKS][S_KNOBS]; volatile uint8_t loop_mode, loop_pos[2], loop_level[2];
    volatile uint8_t todo, fresh, follow, test, run, hush, fade, engine; uint8_t pad2[11]; uint8_t drum_on, strong; uint8_t pad3[2]; float pedal[2]; volatile uint8_t dirty, changed, host, pad4; uint16_t reset, reset_at; uint8_t flash[8];
} state_t;
#define AT(t, f, o) _Static_assert(__builtin_offsetof(t, f) == (o), #f)
AT(state_t, p, 0x24c); AT(state_t, record, 0x61c); AT(state_t, now, 0x81c); AT(state_t, length, 0x828); AT(state_t, order, 0x830); AT(state_t, loaded, 0x83b); AT(state_t, knob, 0x848); AT(state_t, loop_mode, 0xadc); AT(state_t, todo, 0xae1);
AT(state_t, engine, 0xae8); AT(state_t, drum_on, 0xaf4); AT(state_t, pedal, 0xaf8); AT(state_t, dirty, 0xb00); AT(state_t, reset, 0xb04); AT(state_t, flash, 0xb08); AT(settings_t, auto_cab, 0x11); AT(settings_t, sleep, 0x16); AT(settings_t, foot2, 0x23);
AT(settings_t, foot, 0x2d); AT(settings_t, toe, 0x7a); AT(settings_t, midi_ch, 0x88); AT(settings_t, geq, 0x94); AT(settings_t, rec_vol, 0x114); AT(settings_t, ref, 0x11c); AT(settings_t, genre, 0x11e); AT(settings_t, drum_vol, 0x125);
AT(settings_t, msg, 0x1ee); AT(settings_t, usb_mode, 0x248); AT(patch_t, order, 0x28); AT(patch_t, knob, 0x60); AT(patch_t, loop_pos, 0x2f4); AT(patch_t, foot, 0x300); AT(patch_t, ctrl, 0x374); _Static_assert(sizeof(patch_t) == 0x3d0 && sizeof(settings_t) == 0x24c, "records");
#define G (*(state_t *)0x2025f370)
#define MODULE ((volatile uint32_t *)0x20262db0)                                             /* the module each place runs */
#define LIB (*(uint8_t *volatile *)0x2025e3a8)
#endif
