/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* MIDI in, our own: a reader that keeps its place between calls, so a message may arrive in pieces and with clock ticks inside; every knob of every effect on a channel of its own; tempo from the clock by regression, drums that keep to the beat of the clock.
 * What control and program changes on the normal channel do: actions.c. */
#include "engine.h"
double drums_beat(void); void drums_nudge(double beats);
#ifndef SIM
#include "../ui/fw.h"
void midi_rest(int kind, int port, int ch, const uint8_t *m, int n);
static void call_old(int kind, int port, int ch, uint8_t *m, int n) { midi_rest(kind, port, ch, m, n); }
static void out(int port, const uint8_t *m, int n) { midi_out(port, m, n); }
static int source_ok(int port) { return (midi_source() + 1) >> port & 1; }
static int clock_from(void) { return clock_source(); }
static int tempo_now(void) { return tempo_get(); }
static void tempo_put(int bpm) { tempo_set(bpm, 1); }
static void drums_go(int on) { drum_on_set(on); }
static volatile uint32_t blk, blk_at;                                                        /* time in cycles of 600 MHz: audio blocks, and the system timer (24 bits, counting down) since the last one */
void clock_block(void) { blk_at = *(volatile uint32_t *)0xe000e018; blk++; }
static uint32_t cycles(void) { uint32_t b, a, n; do { b = blk; a = blk_at; n = *(volatile uint32_t *)0xe000e018; } while (b != blk); return b * 870748u + ((a - n) & 0xffffff); }
#define OPT ((volatile uint8_t *)(0x2025f370 + 0x249))                                       /* two bytes of the settings record nothing else uses: [0] knob channel, 0 off; [1] start and stop, 1 take, 2 send */
#define DIRTY (*(volatile uint8_t *)(0x2025f370 + 0xb00))
#else
extern void call_old(int, int, int, uint8_t *, int), out(int, const uint8_t *, int), knob_part(float, int, int), tempo_put(int), drums_go(int); extern int source_ok(int), knob_count(int), clock_from(void), tempo_now(void); extern uint32_t cycles(void); extern uint8_t OPT[2], DIRTY;
void clock_block(void) { }
#endif
int midi_knob_channel(void) { return OPT[0] <= 16 ? OPT[0] : 0; }
void midi_knob_channel_set(int c) { OPT[0] = (uint8_t)c; DIRTY = 1; }
int midi_transport(void) { return OPT[1] & 3; }
void midi_transport_set(int b) { OPT[1] = (uint8_t)b; DIRTY = 1; }

/* ---- clock: the last 48 ticks, their times against their numbers, least squares. Late ticks (a busy screen) only ever add, so the line is drawn again without those that lie far above it */
enum { TICKS = 48 };
static struct { uint32_t t[TICKS]; int n; uint32_t last; } ck[2]; volatile float e_clock_bpm; static volatile int e_tick, e_run; static volatile uint32_t e_tick_t; static int shown;
static float line(int p, float *late) {                                                       /* cycles per tick */
    int n = ck[p].n < TICKS ? ck[p].n : TICKS; uint32_t t0 = ck[p].t[(ck[p].n - n) % TICKS]; double a = 0, b = 0, cut = 1e18;
    for (int go = 0; go < 3; go++) { double sx = 0, sy = 0, xx = 0, xy = 0, m = 0; for (int i = 0; i < n; i++) { double y = (double)(ck[p].t[(ck[p].n - n + i) % TICKS] - t0); if (go && y - (a + b * i) > cut) continue; m++; sx += i; sy += y; xx += (double)i * i; xy += i * y; } double d = m * xx - sx * sx; if (m < 6 || d <= 0) break; b = (m * xy - sx * sy) / d; a = (sy - b * sx) / m; cut = go ? 3e5 : 9e5; }     /* 1.5 ms, then 0.5 */
    double e = (double)(ck[p].t[(ck[p].n - 1) % TICKS] - t0) - (a + b * (n - 1)); *late = (float)(e < 0 ? 0 : e); return (float)b;
}
static void tick(int p) {
    uint32_t t = cycles(); if (ck[p].n && t - ck[p].last > 60000000u) ck[p].n = 0;              /* 0.1 s without a tick: a new start */
    ck[p].t[ck[p].n % TICKS] = t; ck[p].last = t; ck[p].n++; if (ck[p].n > 1 << 20) ck[p].n -= 1 << 19;
    int s = clock_from(); if (!(s == 3 || s == 4 || s == p + 1)) return;
    if (e_run) e_tick++;
    if (ck[p].n < 13) return;
    float late, per = line(p, &late), bpm = 25e6f * 60.f / per; if (!(bpm > 30 && bpm < 260)) return; if (e_clock_bpm > 0 && bpm - e_clock_bpm < 2 && e_clock_bpm - bpm < 2) bpm = e_clock_bpm + (bpm - e_clock_bpm) * .06f; e_clock_bpm = bpm; e_tick_t = t - (uint32_t)late;
    int whole = (int)(bpm + .5f); whole = whole < 40 ? 40 : whole > 250 ? 250 : whole; float d = bpm - (float)shown; if (d > .8f || d < -.8f || tempo_now() != shown) { shown = whole; if (tempo_now() != whole) tempo_put(whole); }
}
float clock_fine(int bpm) { if (cycles() - e_tick_t > 120000000u) e_clock_bpm = 0; float c = e_clock_bpm, d = c - (float)bpm; return c > 0 && d < 1.f && d > -1.f ? c : (float)bpm; }      /* what the drums play at: the clock's own figure while it runs and agrees with the tempo shown */
void clock_phase(void) {                                                                      /* once an audio block: the drums a little towards the clock's beat */
    if (!e_run || e_clock_bpm <= 0) return; double at = drums_beat(); if (at < 0) return; int k = e_tick; if (k < 1) return; uint32_t t = e_tick_t; double want = (k - 1) / 24. + (double)(cycles() - t) * (double)e_clock_bpm / 36e9, e = want - at; e -= (int)(e + (e < 0 ? -.5 : .5)); drums_nudge(e > .05 ? e : e < -.05 ? e + 1 : e * .02);                 /* far off: forward to the next beat that fits */
}
static void system_(int p, uint8_t *m, int n) {
    out(0, m, n); out(1, m, n);
    if (*m == 0xf8) tick(p);
    else if ((*m == 0xfa || *m == 0xfb || *m == 0xfc) && (midi_transport() & 1) && source_ok(p)) { if (*m == 0xfc) { e_run = 0; drums_go(0); } else { if (*m == 0xfa) e_tick = 0; e_run = 1; drums_go(1); } }
}
/* tells others when our drums start and stop; called from the audio block, as the firmware sends its clock from a timer interrupt */
void midi_drums(int drums_on) { if ((midi_transport() & 2) && !e_run) { static const uint8_t a = 0xfa, z = 0xfc; out(0, drums_on ? &a : &z, 1); out(1, drums_on ? &a : &z, 1); } }

static void whole(int p, uint8_t *m, int n) {
    int k = m[0] >> 4 & 7, ch = m[0] & 15; if (m[0] >= 0xf0) { system_(p, m, n); return; }
    if (k == 3 && midi_knob_channel() == ch + 1) {                                            /* controller = 11 x block + knob */
        out(0, m, n); out(1, m, n); int s = m[1] / 11, i = m[1] % 11; if (source_ok(p) && s < 11 && i < knob_count(s)) knob_part((float)m[2] * (1.f / 127.f), s, i); return;
    }
    call_old(k, p, ch, m, n);
}
static struct { uint8_t m[3]; uint8_t have, need, skip; } rx[2];
int e_midi(int port, const uint8_t *b, int n) {                                              /* for 0x15d8c: bytes as they come */
    if (port < 0 || port > 1) return n;
    for (int i = 0; i < n; i++) {
        uint8_t c = b[i]; if (c >= 0xf8) { uint8_t r[3] = { c, 0, 0 }; if (c != 0xf9 && c != 0xfd) whole(port, r, 1); continue; }
        if (c >= 0xf0) { static const uint8_t len[8] = { 0, 2, 3, 2, 0, 0, 1, 0 }; rx[port].skip = c == 0xf0; rx[port].have = 0; rx[port].need = len[c & 7]; rx[port].m[0] = c; if (c == 0xf6) { uint8_t r[3] = { c, 0, 0 }; whole(port, r, 1); rx[port].need = 0; } else if (rx[port].need) rx[port].have = 1; continue; }
        if (c & 0x80) { rx[port].skip = 0; rx[port].m[0] = c; rx[port].have = 1; rx[port].need = (c >> 4) == 0xc || (c >> 4) == 0xd ? 2 : 3; continue; }
        if (rx[port].skip || !rx[port].need || !rx[port].have) continue;
        rx[port].m[rx[port].have++] = c; if (rx[port].have == rx[port].need) { uint8_t r[3] = { rx[port].m[0], rx[port].m[1], rx[port].need == 3 ? rx[port].m[2] : 0 }; whole(port, r, rx[port].need); if (rx[port].m[0] >= 0xf0) rx[port].need = rx[port].have = 0; else rx[port].have = 1; }     /* running status */
    }
    return n;
}
/* messages from USB come whole (editor.c) */
void e_usb(uint8_t *m, int n) { if (m[0] & 0x80) whole(1, m, n); }
