/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Two screens for the pedal itself. Hardware check: BACK and SAVE held while the pedal starts, the keys that opened the original test mode; everything that can be pressed, turned or plugged ticks itself off. And the question before another boot loader goes in. */
enum { SC_BOOT = 0x14, SC_CHECK = 0x13 };
typedef struct { uint32_t boot_version, guard, why, new_version; int boot, program, sent, back, in_db, new_boot; } health_t;          /* ../engine/bootarea.c: whose boot loader (0 unknown, 1 the original's, 2 ours) and which; the flash chip's guard, bit 31: not up; why the pedal started; the firmware's own sum (-1 damaged, 1 has none, 2 whole); MIDI messages sent and come back; the guitar's level; the boot loader that waits to go in */
void health_look(health_t *h), health_step(health_t *h), health_midi(int on); int boot_go(void); void restart_now(void);
static struct { uint32_t keys; int turns[4], first[9], last[9]; uint16_t moved; uint8_t knobs, color; } ck; static health_t hl; static uint32_t ck_t; static int ck_lamp;

static void lit(int id, int x, int y, int w, const char *s, int on) { if (cell(id, hash((uint32_t)on + 7, s))) chip(x, y, w, 26, &F16, s, on ? GREEN : CARD, on ? DARK : INK); }
static void fact(int id, int x, int y, const char *n, const char *v, int good) { if (!cell(id, hash((uint32_t)good + 9, v))) return; box(x, y - 15, 226, 20, BG); int e = text(&F16, x, y, n, DIM, BG, 0); text(&F16, e + 6, y, v, good < 0 ? RED : good ? GREEN : INK, BG, x + 226 - e - 6); }
static void version(char *to, int whose, uint32_t v) { if (whose == 1) cpy(to, "Original V1.0.6"); else if (whose == 2) { char *d = num(cpy(to, "AnalogRefactored "), (int)(v >> 4)); *d++ = '.'; num(d, (int)(v & 15)); } else cpy(to, "unknown"); }
static void draw_check(void) {
    if (ck.color) { static const uint32_t C[5] = { RGB(0xff0000), RGB(0x00ff00), RGB(0x0000ff), RGB(0xffffff), RGB(0x000000) }; page(240 + ck.color); if (cell(1, ck.color)) box(0, 0, W, HGT, C[ck.color - 1]); return; }
    static const char *const K[15] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "Back", "11", "12", "Save", "Para" }, *const A[9] = { "Vol", "1", "2", "3", "4", "5", "6", "Exp 1", "Exp 2" }; char a[40]; page(230);
    if (cell(1, 1)) { text(&F28, 10, 30, "Hardware check", INK, BG, 0); text_right(&F16, 470, 28, "Hold BACK + SAVE: leave", DIM, BG); }
    for (int i = 0, x = 10; i < 15; i++) { int w = K[i][1] > '9' ? 42 : 26; lit(2 + i, x, 40, w - 2, K[i], ck.keys >> i & 1); x += w; }
    for (int i = 0; i < 10; i++) { if (i < 8) num(cpy(a, "FS "), i + 1); else cpy(a, i == 8 ? "Exp 2 a" : "Exp 2 b"); lit(17 + i, i < 8 ? 10 + i * 42 : 346 + (i - 8) * 63, 70, i < 8 ? 40 : 61, a, ck.keys >> (16 + i) & 1); }
    for (int i = 0; i < 4; i++) { num(cpy(a, i ? "Knob  " : "Main  "), ck.turns[i]); if (i) a[5] = (char)('0' + i); if (i) { a[4] = ' '; num(cpy(a + 6, "  "), ck.turns[i]); } lit(27 + i, 10 + i * 116, 100, 112, a, ck.knobs >> i & 1); }
    for (int i = 0; i < 9; i++) { num(cpy(cpy(a, A[i]), " "), ck.last[i]); lit(31 + i, !i ? 10 : i < 7 ? 32 + i * 43 : 334 + (i - 7) * 69, 130, !i ? 63 : i < 7 ? 41 : 67, a, ck.moved >> i & 1); }
    int y = 180; num(a, hl.in_db); cpy(a + len(a), " dB"); fact(41, 10, y, "Guitar in", hl.in_db < -89 ? "silent" : a, hl.in_db > -60);
    int over = hl.sent > 5; fact(42, 10, y + 20, "MIDI out to in", hl.back ? "comes back" : over ? "no cable" : "asked", hl.back > 0); static const char *const L[4] = { "red", "green", "blue", "white" }; fact(43, 10, y + 40, "All lamps", L[ck_lamp & 3], 0);
    { uint32_t q = hl.why; fact(44, 10, y + 60, "Started by", q & 0x90 ? "a watchdog" : q & 1 ? "power" : "a restart", q & 0x90 ? -1 : 0); }
    cpy(cpy(cpy(a, NAME_), ", "), hl.program == 2 ? "whole" : hl.program == 1 ? "carries no sum" : "damaged"); fact(45, 244, y, "Firmware", a, hl.program == 2 ? 1 : hl.program == 1 ? 0 : -1); version(a, hl.boot, hl.boot_version); fact(46, 244, y + 20, "Boot loader", a, 0);
    fact(47, 244, y + 40, "Its place in the flash", hl.guard >> 31 ? "not guarded" : "guarded", hl.guard >> 31 ? 0 : 1); if (cell(48, 1)) text(&F16, 244, y + 60, "Hold PARA: colors of the display", DIM, BG, 226);
}
static int check_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; if (e->type == KEY) {
        if (e->idx == 0x8a) { if (e->act == HOLD) screen_go(SC_HOME, 0); return 0; } if (e->idx >= 0x80) return 0; int k = e->idx; if (k < 26 && e->act == PRESS) ck.keys |= 1u << k;
        if (k == PARA) { if (e->act == HOLD) ck.color = ck.color ? 0 : 1; else if (e->act == CLICK && ck.color) ck.color = (uint8_t)((ck.color + 1) % 6); } return 0;
    }
    if (e->type == ENC && e->idx < 4) { ck.turns[e->idx] = clamp(ck.turns[e->idx] + e->val, -99, 99); ck.knobs |= (uint8_t)(1 << e->idx); return 0; }
    if (e->type == ADC && e->idx < 9) { int i = e->idx; if (ck.first[i] < 0) ck.first[i] = e->val; ck.last[i] = e->val; if (iabs(e->val - ck.first[i]) > 60) ck.moved |= (uint16_t)(1 << i); return 0; }
    return 0;
}
int check_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; __builtin_memset(&ck, 0, sizeof ck); for (int i = 0; i < 9; i++) ck.first[i] = -1; ck_t = millis(); ck_lamp = -1; engine_set(1); health_look(&hl); health_midi(1); enter(check_event, 25); all_adc = 1; return 0; }
void check_run(uint8_t *ctx) { (void)ctx; int n = (int)((millis() - ck_t) / 700); if (n != ck_lamp) { static const uint8_t C[4] = { 1, 2, 4, 7 }; ck_lamp = n; for (int i = 0; i < 19; i++) led(i, C[n & 3], 0, 0); } health_step(&hl); frame(draw_check); }
int check_exit(uint8_t *ctx) { (void)ctx; health_midi(0); for (int i = 0; i < 19; i++) led(i, 0, 0, 0); engine_set(2); return leave(); }

/* ---- another boot loader: only the one who stands at the pedal can say yes ---- */
static int bt_state;                                                                         /* 0 asks, 1 writes, 2 done, else 2 + the answer of boot_go() */
static void draw_boot(void) {
    char a[24]; page(250 + bt_state); if (!cell(1, 1)) return; text(&F34, 10, 41, "Boot loader", INK, BG, 0);
    if (!bt_state) { version(a, hl.new_boot, hl.new_version); int x = text(&F23, 10, 80, "In its place goes: ", DIM, BG, 0); text(&F23, x, 80, a, ORANGE, BG, 0); text(&F19, 10, 114, "This takes about five seconds. If the power goes meanwhile, it may", RED, BG, 460); text(&F19, 10, 136, "take a computer to bring the pedal back. Use its own power supply.", RED, BG, 460); text(&F19, 10, 172, "Your patches, IRs and captures stay.", INK, BG, 460); }
    else if (bt_state == 1) text(&F34, 10, 120, "Writing. Do not switch off.", ORANGE, BG, 0); else if (bt_state == 2) text(&F34, 10, 120, "Done. Restarting", GREEN, BG, 0);
    else if (bt_state == 8) { text(&F28, 10, 100, "Not written. DO NOT SWITCH OFF.", RED, BG, 0); text(&F19, 10, 134, "The old one is gone and the new one is not whole.", INK, BG, 460); } else { text(&F28, 10, 100, "Not written", RED, BG, 0); text(&F19, 10, 134, bt_state == 3 ? "This image does not allow it." : "The old one is still there and works.", INK, BG, 460); }
    if (!bt_state || bt_state == 8) hints(9, "Hold SAVE: write", bt_state ? "" : "Back: leave", ""); else if (bt_state > 2) hints(9, "Back: leave", "", "");
}
static int boot_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; if (e->type != KEY) return 0; if (e->idx == BACK && e->act == CLICK && bt_state != 1 && bt_state != 2 && bt_state != 8) { screen_go(SC_HOME, 0); return 0; }
    if (e->idx == SAVE && e->act == HOLD && (!bt_state || bt_state == 8)) bt_state = 1; return 0;
}
int boot_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; bt_state = 0; health_look(&hl); enter(boot_event, 25); return 0; }
void boot_run(uint8_t *ctx) {
    (void)ctx; static int shown_; frame(draw_boot); if (bt_state != 1 && bt_state != 2) { shown_ = 0; return; } if (++shown_ < 4) return; shown_ = 0;          /* the words are on the display before the pedal has no time any more */
    if (bt_state == 2) { restart_now(); return; } master_set(0); int r = boot_go(); bt_state = 2 + r;
}
static void check_register(void) { screen_register(SC_CHECK, (void *)check_create, (void *)check_exit, (void *)check_run); screen_register(SC_BOOT, (void *)boot_create, (void *)any_exit, (void *)boot_run); }
