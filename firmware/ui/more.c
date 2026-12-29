/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The rest of the screens: start picture, setup with its sub-screens (footswitches, global EQ, pedal calibration, reset), drums, looper, MIDI control. Part of ui.c. */
enum { SC_START = 0, SC_SETUP = 4, SC_FEET = 5, SC_DRUMS = 7, SC_LOOP = 10, SC_GEQ = 11, SC_CAL = 14, SC_RESET = 15, SC_MIDI = 0x12 };
static int faster(int v, int by) { return iabs(v) < 4 ? v : v * by; }
static void head(int id, const char *a, const char *b) { if (cell(id, hash(hash(5, a), b))) { box(10, 10, 460, 38, BG); int e = text(&F34, 10, 41, a, INK, BG, 0); text(&F19, e + 14, 41, b, DIM, BG, 456 - e); } }
static void hints(int id, const char *a, const char *b, const char *c) { const char *t[] = { a, b, c }; if (cell(id, hash(hash(hash(3, a), b), c))) for (int i = 0; i < 3; i++) { box(10 + i * 155, 232, 150, 30, BG); if (t[i][0]) chip(10 + i * 155, 232, 150, 30, &F16, t[i], CARD, INK); } }
static void decibel(item_t *t, const char *n, int v) { dial(t, n, v, -20, 20); cpy(t->val + len(t->val), " dB"); }
static void yes(item_t *t, const char *n, int on, const char *a, const char *b) { words(t, n, on ? a : b); }
static int foot_name(int f, char *to) {                                                      /* a switch function in the setup lists */
    static const char *const n[] = { "None", "Ctrl 1", "Ctrl 2", "Ctrl 3", "Ctrl 4", "Looper", "Drums", "Tuner", "Tap", "Bank +", "Bank −", "Patch +", "Patch −", "Patch A", "Patch B", "Patch C", "Patch D", "Banks", "Drums +", "Drums −", "Pedal A/B", "MIDI", "None", "Ctrl 5", "Ctrl 6", "Ctrl 7", "Ctrl 8", "FX loop", "Scene 1", "Scene 2", "Scene 3", "Scene 4", "Scene +", "Scene −" };
    cpy(to, f >= 0 && f < 34 ? n[f] : "None"); return f;
}
/* the functions in the order of the list; hold takes the first 16 and None, pairs all but Tap (as the firmware's own screen) */
static const uint8_t FLIST[] = { 0, 1, 2, 3, 4, 0x17, 0x18, 0x19, 0x1a, 8, 0x11, 9, 10, 11, 12, 13, 14, 15, 16, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 5, 6, 0x12, 0x13, 0x14, 0x15, 7, 0x1b };
static int foot_step(int f, int d, int kind) {                                               /* kind 0 press, 1 hold, 2 pair */
    int i = 0, n = (int)sizeof FLIST; while (i < n && FLIST[i] != f) i++; if (i == n) i = 0;
    do i = wrap(i + d, n); while ((kind == 1 && i >= 1 && i <= 9) || (kind == 2 && i == 9)); return FLIST[i];
}

#ifndef IMAGE
#define IMAGE "no name"
#endif
__attribute__((used)) static const char MARK[] = "IMAGE=" IMAGE;                               /* the version the build was given: shown at the start and under About */
#define NAME_ (MARK + 6)

/* ================ setup ================ */
enum { S_IN, S_CAB, S_REC, S_USB, S_FEET, S_PEDAL, S_JACK, S_MIDIN, S_MIDOUT, S_MIDPLUS, S_CLOCK, S_LOOK, S_SCHEME, S_MOVE, S_GEQ, S_RESET, S_ABOUT, S_N };
extern int midi_knob_channel(void), midi_transport(void); extern void midi_knob_channel_set(int c), midi_transport_set(int b);                    /* our MIDI: ../engine/midi.c */
static const char *const STABS[] = { "Input", "Cab off", "USB rec", "USB play", "Switches", "Pedals", "Jack", "MIDI in", "MIDI out", "Knobs", "Clock", "Display", "Colors", "Moving", "Global EQ", "Reset", "About" };
static const char *const STITLE[] = { "Input", "Outputs without cabinet", "Recording over USB", "Playing over USB", "Footswitches", "Expression pedals", "EXP 2 / footswitch jack", "MIDI in", "MIDI out", "MIDI: knobs, start, stop", "Tempo clock", "Display", "Colors", "While you move blocks", "Global EQ", "Reset", "About" };
static int spg, cal_pedal;
static void channel(item_t *t, const char *n, int c) { char a[8]; if (c < 0) cpy(a, "Off"); else if (!c) cpy(a, "All"); else num(a, c); words(t, n, a); }
static void setup_item(int i, item_t *t) {
    static const char *const in[] = { "Acoustic", "Electric", "Line", "Line" }, *const md[] = { "Patch", "Stomp", "User" }, *const cv[] = { "Straight", "Slow start", "Fast start" }, *const jk[] = { "Pedal", "One switch", "Two switches" }, *const so[] = { "DIN only", "USB only", "Both" }, *const cl[] = { "Internal", "DIN only", "USB only", "External", "Mixed" }, *const vw[] = { "Overview", "Stage view" }; char a[24];
    t->kind = t->own = 0; t->name[0] = t->val[0] = 0; t->a = t->b = 0;
    switch (spg) {
    case S_IN: if (!i) words(t, "Guitar", in[input_type() & 3]); else if (i == 1) decibel(t, "Level", input_level()); else { static const char *const load[] = { "4.7 Mohm", "1 Mohm", "10 kohm", "10 kohm" }; words(t, "Load on pickup", load[input_type() & 3]); } break;          /* the maker's published figures; the setting switches nothing else */
    case S_CAB: if (i < 2) yes(t, i ? "Right output" : "Left output", no_cab(i), "No cabinet", "With cabinet"); break;
    case S_REC: if (!i) decibel(t, "Level", rec_level()); else yes(t, i == 1 ? "Left" : "Right", rec_wet(i - 1), "With effects", "Dry guitar"); break;
    case S_USB: if (!i) yes(t, "Aux In to USB", aux_usb(), "On", "Off"); else if (i == 1) decibel(t, "Level", mon_level()); else yes(t, "USB mode", usb_legacy(), "Legacy", "Normal"); break;
    case S_FEET: if (!i) words(t, "Set in use", md[clamp(foot_mode(), 0, 2)]); else if (i == 1) yes(t, "Bank switches", bank_direct(), "Load at once", "Wait for A to D"); else words(t, "Functions", "Press PARA"); break;
    case S_PEDAL: if (!i) words(t, "EXP 1 curve", cv[clamp(exp_curve(), 0, 2)]); else if (i == 1) words(t, "Calibrate", cal_pedal ? "EXP 2" : "EXP 1"); else words(t, "Start", "Press PARA"); break;
    case S_JACK: { int m = clamp(jack_mode(1), 0, 2); if (!i) words(t, "Connected", jk[m]); else if (i <= m) { foot_name(exp2_foot_function((i - 1) * 2), a); words(t, i == 1 ? "Switch 9" : "Switch 10", a); } break; }
    case S_MIDIN: if (!i) words(t, "Listen to", so[clamp(midi_source(), 0, 2)]); else channel(t, i == 1 ? "Channel DIN" : "Channel USB", midi_ch(i - 1)); break;
    case S_MIDOUT: if (i < 2) channel(t, i ? "Channel USB" : "Channel DIN", midi_ch(i + 2)); break;
    case S_MIDPLUS: { static const char *const ss[] = { "Not used", "Drums follow", "Drums send", "Both" }; int c = midi_knob_channel(); if (!i) { if (c) num(cpy(a, "Channel "), c); else cpy(a, "Off"); words(t, "All knobs on", a); } else if (i == 1) words(t, "Start and stop", ss[midi_transport()]); break; }
    case S_CLOCK: if (!i) words(t, "Tempo from", cl[clamp(clock_source(), 0, 4)]); else yes(t, i == 1 ? "Send to DIN" : "Send to USB", clock_out() >> (i - 1) & 1, "On", "Off"); break;
    case S_LOOK: if (!i) dial(t, "Brightness", bright(), 0, 100); else if (i == 1) { int s = sleep_get(); if (s) cpy(num(a, s / 60), " min"); else cpy(a, "Never"); words(t, "Goes dark", a); } else words(t, "Home screen", vw[view_get() == 1]); break;
    case S_SCHEME: { static const char *const n[] = { "GP-200", "GP-200R", "GP-200X", "Forest", "Neon", "Copper", "Ice" }, *const c[] = { "Gold, black", "Red, silver", "Blue, red", "Lime, sea green", "Pink, violet", "Copper, sage", "Cyan, violet" }; if (!i) words(t, "Scheme", n[scheme_get()]); else if (i == 1) words(t, "Its colors", c[scheme_get()]); break; }
    case S_MOVE: if (!i) yes(t, "Sound", mute_moving(), "Silent", "Goes on"); break;
    case S_GEQ: if (!i) yes(t, "Global EQ", geq_on(), "On", "Off"); else if (i == 1) { dial(t, "Level", (int)(geq_get(30) + .5f), 0, 100); } else words(t, "Bands", "Press PARA"); break;
    case S_RESET: if (i == 1) words(t, "Choose what", "Press PARA"); break;
    }
}
static void setup_turn(int i, int v) {
    int one = v > 0 ? 1 : -1, on = v > 0; switch (spg) {
    case S_IN: if (!i) input_type_set(clamp(input_type() + one, 0, 2)); else if (i == 1) input_level_set(clamp(input_level() + faster(v, 2), -20, 20)); break;
    case S_CAB: if (i < 2) no_cab_set(i, on); break;
    case S_REC: if (!i) rec_level_set(clamp(rec_level() + faster(v, 2), -20, 20)); else rec_wet_set(i - 1, on); break;
    case S_USB: if (!i) aux_usb_set(on); else if (i == 1) mon_level_set(clamp(mon_level() + faster(v, 2), -20, 20)); else if ((usb_legacy() != 0) != on) usb_legacy_set(on); break;
    case S_FEET: if (!i) { foot_mode_set(clamp(foot_mode() + one, 0, 2)); bank_of = -1; } else if (i == 1) bank_direct_set(on); break;
    case S_PEDAL: if (!i) exp_curve_set(clamp(exp_curve() + one, 0, 2)); else if (i == 1) cal_pedal = on; break;
    case S_JACK: { int m = clamp(jack_mode(1), 0, 2); if (!i) jack_mode_set(1, clamp(m + one, 0, 2)); else if (i <= m) exp2_foot_set((i - 1) * 2, foot_step(exp2_foot_function((i - 1) * 2), one, 0)); break; }
    case S_MIDIN: if (!i) midi_source_set(clamp(midi_source() + one, 0, 2)); else midi_ch_set(i - 1, clamp(midi_ch(i - 1) + one, 0, 16)); break;
    case S_MIDOUT: if (i < 2) midi_ch_set(i + 2, clamp(midi_ch(i + 2) + one, -1, 16)); break;
    case S_MIDPLUS: if (!i) midi_knob_channel_set(clamp(midi_knob_channel() + one, 0, 16)); else if (i == 1) midi_transport_set(clamp(midi_transport() + one, 0, 3)); break;
    case S_CLOCK: if (!i) clock_source_set(clamp(clock_source() + one, 0, 4)); else clock_out_set(on ? clock_out() | i : clock_out() & ~i); break;
    case S_LOOK: if (!i) bright_set(clamp(bright() + faster(v, 2), 0, 100)); else if (i == 1) { static const int16_t s[] = { 300, 1800, 0 }; int n = sleep_get(), k = n == 300 ? 0 : n == 1800 ? 1 : 2; sleep_set(s[clamp(k + one, 0, 2)]); } else view_set(on); break;
    case S_SCHEME: if (!i) scheme_set(clamp(scheme_get() + one, 0, 6)); break;
    case S_MOVE: if (!i) mute_moving_set(!on); break;
    case S_GEQ: if (!i) geq_on_set(on); else if (i == 1) geq_step(30, faster(v, 5)); break;
    }
}
static void draw_setup(void) {
    page(120 + (spg == S_ABOUT)); if (cell(1, 1)) chip(10, 14, 60, 34, &F19, "SETUP", INK, DARK); if (cell(2, hash(4, STITLE[spg]))) { box(80, 12, 290, 38, BG); text(&F28, 80, 41, STITLE[spg], INK, BG, 290); }
    { char a[16]; cpy(cpy(num(a, spg + 1), " of "), ""); num(a + len(a), S_N); if (cell(3, hash(2, a))) { box(376, 12, 94, 38, BG); text_right(&F19, 470, 40, a, DIM, BG); } }
    if (spg == S_ABOUT) { if (cell(4, 1)) { { int e = text(&F28, 10, 126, "Version ", INK, BG, 0); text(&F28, e, 126, NAME_, ORANGE, BG, 0); } text(&F19, 10, 156, ABOUT_EFFECTS " effects, 44 amp voices, 24 captures, 70 cabinets", INK, BG, 0); text(&F19, 10, 182, "Copyright 2026 David G MacDonald, GPL-3.0-or-later", INK, BG, 0); text(&F19, 10, 208, "Lettering: Barlow Condensed, SIL Open Font License 1.1", DIM, BG, 0); text(&F19, 10, 234, "Updater: two middle switches and PARA while switching on", DIM, BG, 0); } }
    else for (int i = 0; i < 3; i++) { item_t t; setup_item(i, &t); item_draw(4 + i, i, &t, 1); }
    int a = clamp(spg - 2, 0, S_N - 5); if (cell(7, (uint32_t)(spg + 1))) { box(0, 54, W, 32, BG); for (int i = 0; i < 5; i++) chip(14 + i * 91, 55, 88, 30, &F19, STABS[a + i], a + i == spg ? INK : CARD, a + i == spg ? DARK : INK); if (a) aside(3, 70, 0, INK); if (a < S_N - 5) aside(472, 70, 1, INK); }
}
static int setup_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; if (e->type == ENC) { if (e->idx) setup_turn(e->idx - 1, e->val); else spg = wrap(spg + e->val, S_N); return 0; }
    if (e->type == KEY && e->idx == PARA) { if (e->act == CLICK) { static const uint8_t go_to[S_N] = { [S_FEET] = SC_FEET, [S_PEDAL] = SC_CAL, [S_GEQ] = SC_GEQ, [S_RESET] = SC_RESET }; if (go_to[spg]) screen_go(go_to[spg], 0); else spg = wrap(spg + 1, S_N); } return 0; }
    if (e->type == KEY && e->idx == 11 && e->act == CLICK) { spg = 0; return 0; }
    return 1;
}
int setup_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; int b = screen_before(); if (b != SC_FEET && b != SC_CAL && b != SC_GEQ && b != SC_RESET) spg = 0; enter(setup_event, 25); return 0; }
void setup_run(uint8_t *ctx) { (void)ctx; frame(draw_setup); }

/* ================ what the footswitches do ================ */
static int fsel, fask;                                                                       /* 0..7 switches, 8..11 pairs, 12 reset of the set */
static const char *const SETS[] = { "Patch", "Stomp", "User" };
static void draw_feet(void) {
    int m = clamp(foot_mode(), 0, 2); char a[24], b[24]; page(130); cpy(cpy(cpy(a, "Set in use: "), SETS[m]), ""); head(1, "Footswitches", a); static const char *const pair[] = { "1 and 5", "5 and 6", "6 and 7", "7 and 8" };
    for (int i = 0; i < 8; i++) {
        foot_name(foot_get(m, 2 * i), a); foot_name(foot_get(m, 2 * i + 1), b); int me = fsel == i; if (!cell(2 + i, hnum(hash(hash(3, a), b), me))) continue; int x = 10 + (i & 3) * 116, y = 52 + (i >> 2) * 53; uint32_t k = me ? INK : CARD; round_box(x, y, 112, 49, 4, k, BG);
        char n[2] = { (char)('1' + i), 0 }; text(&F16, x + 7, y + 18, n, me ? DEEP : ORANGE, k, 0); text(&F19, x + 20, y + 20, a, me ? DARK : INK, k, 88); if (b[0] != 'N') text(&F16, x + 20, y + 40, b, me ? RGB(0x3a3428) : DIM, k, 88);
    }
    for (int i = 0; i < 4; i++) { foot_name(foot_get(m, 16 + i), a); int me = fsel == 8 + i; if (!cell(10 + i, hnum(hash(4, a), me))) continue; int x = 10 + i * 116; uint32_t k = me ? INK : CARD; round_box(x, 158, 112, 40, 4, k, BG); text(&F16, x + 7, 173, pair[i], me ? DEEP : ORANGE, k, 0); text(&F16, x + 7, 192, a, me ? DARK : INK, k, 100); }
    int all = fsel == 12; if (cell(14, (uint32_t)(all * 2 + fask + 1))) { chip(10, 203, 460, 25, &F16, !all ? "Reset this set to the factory's functions" : fask ? "Press PARA again to reset this set. BACK: leave it" : "Press PARA to reset this set to the factory's functions", all ? ORANGE : CARD, all ? DARK : DIM); }
    a[0] = b[0] = 0; if (fsel < 8) { foot_name(foot_get(m, 2 * fsel), cpy(a, "Press: ")); foot_name(foot_get(m, 2 * fsel + 1), cpy(b, "Hold: ")); } else if (fsel < 12) foot_name(foot_get(m, 8 + fsel), cpy(a, "Both: ")); char c[24]; cpy(cpy(c, "Set: "), SETS[m]); hints(15, a, b, c); if (cell(16, 1)) for (int i = 0; i < 3; i++) to_knob(i, ORANGE);
}
static int feet_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; int m = clamp(foot_mode(), 0, 2), v = e->val, d = v > 0 ? 1 : -1;
    if (e->type == ENC) {
        fask = 0; if (!e->idx) fsel = clamp(fsel + d, 0, 12); else if (e->idx == 1) { if (fsel < 8) foot_set(m, 2 * fsel, foot_step(foot_get(m, 2 * fsel), d, 0)); else if (fsel < 12) foot_set(m, 8 + fsel, foot_step(foot_get(m, 8 + fsel), d, 2)); }
        else if (e->idx == 2) { if (fsel < 8) foot_set(m, 2 * fsel + 1, foot_step(foot_get(m, 2 * fsel + 1), d, 1)); } else foot_mode_set(clamp(m + d, 0, 2));
        return 0;
    }
    if (e->type != KEY) return 1;
    if (e->idx >= 0x90) { if (e->act == CLICK) { fsel = e->idx == 0x90 ? 8 : e->idx - 0x94 + 9; fask = 0; } return 0; }
    if (e->idx >= FOOT) { if (e->act == CLICK && e->idx < FOOT + 8) { fsel = e->idx - FOOT; fask = 0; } return 0; }
    if (e->idx == PARA) { if (e->act == CLICK) { if (fsel < 12) fsel++; else if (!fask) fask = 1; else { reset_start(3 + m); fask = 0; fsel = 0; } } return 0; }
    if (e->idx == BACK && e->act == CLICK) { if (fask) fask = 0; else screen_go(SC_SETUP, 0); return 0; }
    return 1;
}
int feet_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; fsel = fask = 0; enter(feet_event, 25); return 0; }
int feet_exit(uint8_t *ctx) { (void)ctx; bank_of = -1; return leave(); }
void feet_run(uint8_t *ctx) { (void)ctx; frame(draw_feet); }

/* ================ global EQ ================ */
/* parameters of the firmware: low cut 1 freq, 2 Q; low shelf 3 switch, 4 freq, 5 Q, 6 gain; bands 7 + 4 n: switch, freq, Q, gain; high shelf 23 switch, 24 freq, 25 Q, 26 gain; high cut 28 freq, 29 Q; 30 level */
static int gb; static float gs[31];
static float lg2(float x) { union { float f; int32_t i; } u = { x }; int e = (u.i >> 23) - 127; u.i = (u.i & 0x7fffff) | 0x3f800000; float m = u.f; return (float)e + 1.442695f * (-1.7417939f + (2.8212026f + (-1.4699568f + (.44717955f - .056570851f * m) * m) * m) * m); }
static float ex2(float x) { int i = (int)x; if (x < 0 && (float)i != x) i--; float f = x - (float)i; union { int32_t i; float f; } u = { (i + 127) << 23 }; return u.f * (1 + f * (.6931472f + f * (.2402265f + f * (.0555041f + f * .0096181f)))); }
static float warp(float f) { float t = f / 88200.f; return sin_turn(t) / sin_turn(t + .25f); }            /* tan(pi f / 44100) */
static float shape(int kind, float x, float q, float g) {                                    /* the filter's gain in dB at x = place / its own frequency (RBJ prototypes) */
    float A = ex2(g * .0830482f), x2 = x * x, d = (1 - x2) * (1 - x2), n = 1, s = root(A) / q;
    if (kind == 0) { n = x2 * x2; d += x2 / (q * q); } else if (kind == 1) { n = 1; d += x2 / (q * q); } else if (kind == 2) { n = d + x2 * A * A / (q * q); d += x2 / (q * q * A * A); }
    else if (kind == 3) { n = A * A * ((A - x2) * (A - x2) + s * s * x2); d = (1 - A * x2) * (1 - A * x2) + s * s * x2; } else { n = A * A * ((1 - A * x2) * (1 - A * x2) + s * s * x2); d = (A - x2) * (A - x2) + s * s * x2; }
    if (n < 1e-9f) n = 1e-9f;
    if (d < 1e-9f) d = 1e-9f;
    return 3.0103f * (lg2(n) - lg2(d));
}
static float curve(float f) {
    float w = warp(f), g = 0; if (gs[1] >= 20) g += shape(0, w / warp(gs[1]), gs[2], 0); if (gs[28] <= 20000) g += shape(1, w / warp(gs[28]), gs[29], 0); if (gs[3] > .5f && gs[6] != 0) g += shape(3, w / warp(gs[4]), gs[5], gs[6]); if (gs[23] > .5f && gs[26] != 0) g += shape(4, w / warp(gs[24]), gs[25], gs[26]);
    for (int b = 7; b < 23; b += 4) if (gs[b] > .5f && gs[b + 3] != 0) g += shape(2, w / warp(gs[b + 1]), gs[b + 2], gs[b + 3]);
    return g;
}
static const uint8_t GK[8][3] = { { 0, 30, 0 }, { 1, 0, 2 }, { 4, 6, 5 }, { 8, 10, 9 }, { 12, 14, 13 }, { 16, 18, 17 }, { 20, 22, 21 }, { 24, 26, 25 } };       /* band: frequency, gain, Q; high cut is 8 */
static void geq_item(int i, int *k, const char **n) { static const char *const t[] = { "Freq", "Gain", "Q" }, *const at[] = { "", "Cuts below", "Bass shelf at", "Band 1 at", "Band 2 at", "Band 3 at", "Band 4 at", "Treble shelf at", "Cuts above" }; *n = i ? t[i] : at[gb]; if (!gb) { *k = i == 1 ? 30 : i ? -1 : -2; *n = i ? "Level" : "Global EQ"; } else if (gb == 8) *k = i == 1 ? -1 : i ? 29 : 28; else *k = gb == 1 && i == 1 ? -1 : GK[gb][i]; }
static void draw_geq(void) {
    static const char *const tb[] = { "Level", "Lo cut", "Bass", "Band 1", "Band 2", "Band 3", "Band 4", "Treble", "Hi cut" }; page(140); int on = geq_on(); uint32_t h = 7; for (int i = 0; i < 31; i++) { gs[i] = geq_get(i); h = hnum(h, (int)(gs[i] * 100)); }
    if (cell(1, hnum(h, on * 16 + gb))) {
        round_box(10, 44, 460, 118, 6, CARD, BG); for (int d = -10; d <= 10; d += 10) box(16, 103 - d * 5 / 2, 448, 1, d ? RAIL : DIM); static const int16_t fr[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 }; static const char *const fn[] = { "50", "100", "200", "500", "1k", "2k", "5k", "10k" };
        for (int i = 0; i < 8; i++) { int x = 16 + (int)((lg2((float)fr[i]) - 4.3219f) * 44.95f); box(x, 50, 1, 92, RAIL); text(&F16, x + 3, 157, fn[i], DIM, CARD, 0); }
        int last = 0; for (int x = 0; x < 448; x++) { float g = curve(20.f * ex2((float)x / 44.95f)); int y = 103 - (int)(g * 2.5f + (g < 0 ? -.5f : .5f)); y = clamp(y, 48, 144); int a = x ? last : y, lo = a < y ? a : y, hi = a < y ? y : a; box(16 + x, lo - 1, 1, hi - lo + 3, on ? ORANGE : DIM); last = y; }
    }
    for (int i = 0; i < 3; i++) {
        int k; const char *n; geq_item(i, &k, &n); char v[24]; v[0] = 0; if (k == -2) cpy(v, on ? "On" : "Off"); else if (k >= 0) { geq_text(k, v, 20); v[20] = 0; } else n = ""; if (!cell(2 + i, hash(hash(3, n), v))) continue;
        int x = 10 + i * 155; box(x, 170, 150, 94, BG); to_knob(i, n[0] ? ORANGE : BG); if (!n[0]) continue; round_box(x, 170, 150, 90, 6, CARD, BG); text(&F19, x + 12, 194, n, DIM, CARD, 0); static const font_t *const f[] = { &F34, &F28, &F23 }; text(fit(v, 126, f, 3), x + 12, 240, v, ORANGE, CARD, 126);
    }
    char t[9][24]; for (int i = 0; i < 9; i++) cpy(t[i], tb[i]); tabs_draw(7, 6, t, 9, gb);
}
static int geq_turns(int k, int v) {                                                         /* steps grow with the frequency; two parameters count backwards */
    int up = k == 24 || k == 28 ? -1 : 1; if (k == 1 || k == 28 || (k > 3 && (k & 3) == 0)) { float f = geq_get(k); int s = (int)(f * (iabs(v) > 3 ? .06f : iabs(v) > 1 ? .02f : .003f) + .5f); return up * v * (s < 1 ? 1 : s); } return up * faster(v, 5);
}
static int geq_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; if (e->type == ENC) {
        if (!e->idx) { gb = wrap(gb + (e->val > 0 ? 1 : -1), 9); return 0; } int k; const char *n; geq_item(e->idx - 1, &k, &n); if (k == -2) geq_on_set(e->val > 0); if (k < 0) return 0;
        if ((gb == 2 || gb == 7) && geq_get(gb == 2 ? 3 : 23) < .5f) geq_step(gb == 2 ? 3 : 23, 1);       /* the shelves come switched off and the original screen could not reach them */
        geq_step(k, geq_turns(k, e->val)); return 0;
    }
    if (e->type == KEY && e->idx == PARA) { if (e->act == CLICK) gb = wrap(gb + 1, 9); if (e->act == HOLD) geq_on_set(!geq_on()); return 0; }
    if (e->type == KEY && e->idx == BACK && e->act == CLICK) { screen_go(SC_SETUP, 0); return 0; }
    return 1;
}
int geq_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; gb = 0; enter(geq_event, 25); return 0; }
void geq_run(uint8_t *ctx) { (void)ctx; frame(draw_geq); }

/* ================ calibrating a pedal ================ */
static int cstep, cok, cnow, cheel, ctoe, cstrong;
static void draw_cal(void) {
    static const char *const a[] = { "Lift the pedal fully up,", "Press the pedal fully down,", "Press it down hard,", "" }, *const b[] = { "towards the heel", "towards the toe", "so that the switch at the end clicks", "" }; page(150 + (cstep == 3)); head(1, cal_pedal ? "Calibrate EXP 2" : "Calibrate EXP 1", "");
    if (cstep == 3) { if (cell(2, (uint32_t)cok + 1)) { text(&F34, 10, 110, cok ? "Done" : "That did not work", cok ? GREEN : RED, BG, 0); text(&F19, 10, 142, cok ? "The new ends are stored." : "The two ends were too close together. The old ones still count.", INK, BG, 0); } hints(4, "Press: leave", "", ""); return; }
    if (cell(2, (uint32_t)cstep + 1)) { box(10, 70, 460, 70, BG); text(&F28, 10, 96, a[cstep], ORANGE, BG, 0); text(&F28, 10, 128, b[cstep], INK, BG, 0); }
    int w = clamp(cnow * 440 / 255, 0, 440); if (cell(3, (uint32_t)w + 1)) { round_box(10, 160, 460, 34, 6, CARD, BG); box(20, 170, 440, 14, RAIL); box(20, 170, w, 14, BLUE); }
    hints(4, "Press: next", "Back: leave", "");
}
static int cal_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; if (e->type == ENC) return 0; if (e->type == ADC) { if (e->idx == 0) return 1; if (e->idx == 7 + cal_pedal) { int v = e->val; cnow = v; if (!cstep) { if (v < cheel || cheel < 0) cheel = v; } else if (cstep == 1) { if (v > ctoe) ctoe = v; } else if (cstep == 2 && v > cstrong) cstrong = v; } return 0; }
    if (e->type != KEY) return 1;
    if (e->idx == PARA && (e->act == CLICK || e->act == HOLD)) {
        if (cstep == 3) screen_go(SC_SETUP, 0); else if (!cstep) { cstep = 1; ctoe = cnow; } else if (cstep == 1 && !cal_pedal) { cstep = 2; cstrong = cnow; } else { cok = !(exp_store(cal_pedal, cheel, ctoe, cal_pedal ? 0xfff : cstrong) & 0xff); cstep = 3; } return 0;
    }
    if (e->idx == BACK && (e->act == CLICK || e->act == HOLD)) screen_go(SC_SETUP, 0);
    return 0;
}
int cal_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; cstep = 0; cnow = cheel = v_adc(7 + cal_pedal); ctoe = cstrong = -1; enter(cal_event, 25); all_adc = 1; return 0; }
void cal_run(uint8_t *ctx) { (void)ctx; frame(draw_cal); }

/* ================ reset ================ */
static int rsel, rstate, ryes, rdone; static float rvol;                                     /* state 0 choose, 1 sure?, 2 at work, 3 done */
static void draw_reset(void) {
    static const char *const n[] = { "Global settings", "Factory patches", "Everything" }, *const d[] = { "Setup goes back to its start values. Patches stay.", "Places 01-A to 32-D get our 128 presets. What you saved there is lost.", "Settings, all 256 patches, your IRs and captures. All of it is lost." }; page(160 + rstate);
    head(1, "Reset", "");
    if (rstate == 2) { if (cell(2, 1)) text(&F28, 10, 90, "Resetting. Do not switch off.", ORANGE, BG, 0); if (cell(3, (uint32_t)rdone + 1)) { char a[8]; box(10, 110, 460, 24, CARD); box(10, 110, clamp(rdone * 460 / 100, 0, 460), 24, ORANGE); box(10, 146, 120, 40, BG); per_cent(a, rdone); text(&F34, 10, 178, a, INK, BG, 0); } return; }
    if (rstate == 3) { if (cell(2, 1)) { text(&F34, 10, 110, "Done", GREEN, BG, 0); } hints(9, "Press: home", "", ""); return; }
    for (int i = 0; i < 3; i++) { int me = i == rsel; if (!cell(2 + i, (uint32_t)me + 1)) continue; int y = 56 + i * 52; uint32_t k = me ? INK : CARD; round_box(10, y, 460, 48, 4, k, BG); text(&F23, 20, y + 21, n[i], me ? DARK : INK, k, 0); text(&F16, 20, y + 40, d[i], me ? RGB(0x3a3428) : DIM, k, 440); }
    if (!rstate) hints(9, "Turn: choose", "Press: go on", "Back: leave"); else if (cell(9, (uint32_t)ryes + 1)) { text(&F23, 10, 250, "Are you sure?", RED, BG, 0); chip(165, 226, 150, 34, &F23, "No", ryes ? CARD : INK, ryes ? INK : DARK); chip(320, 226, 150, 34, &F23, "Yes, reset", ryes ? RED : CARD, ryes ? DARK : INK); }
}
static int reset_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; if (e->type == ADC) { if (e->idx == 0) { if (rstate != 2) return 1; rvol = (float)e->val / 255.f; } return 0; }
    if (e->type == ENC) { if (!e->idx && !rstate) rsel = clamp(rsel + (e->val > 0 ? 1 : -1), 0, 2); else if (!e->idx && rstate == 1) ryes = e->val > 0; return 0; }
    if (e->type != KEY) return rstate != 2;
    if (e->idx == PARA && e->act == CLICK) { if (!rstate) { rstate = 1; ryes = 0; } else if (rstate == 1) { if (!ryes) rstate = 0; else { rvol = master_get(); master_set(0); rstate = 2; rdone = 0; reset_start(rsel); } } else if (rstate == 3) screen_go(SC_HOME, 0); }
    if (e->idx == BACK && rstate != 2) { if (e->act == HOLD) screen_go(SC_HOME, 0); else if (e->act == CLICK) { if (rstate == 1) rstate = 0; else screen_go(rstate ? SC_HOME : SC_SETUP, 0); } }
    return 0;
}
int reset_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; rsel = rstate = ryes = 0; enter(reset_event, 25); all_adc = 1; return 0; }
void reset_run(uint8_t *ctx) { (void)ctx; if (rstate == 2) { rdone = reset_step(); if (rdone > 99) { rstate = 3; master_set(rvol); bank_of = pick_at = -1; } } frame(draw_reset); }

/* ================ drums ================ */
typedef struct { int16_t genre, style; uint16_t bpm; uint8_t follow, vol; } drum_t;
enum { GENRES = 8 };
static void draw_drums(void) {
    drum_t d; drum_get(&d); int on = drum_on(), n = drum_styles(d.genre); char a[24]; page(170); head(1, "Drums", ""); if (cell(2, (uint32_t)on + 1)) chip(370, 12, 100, 34, &F23, on ? "Playing" : "Stopped", on ? BLUE : CARD, on ? NAVY : DIM);
    for (int i = 0; i < GENRES; i++) { int me = i == d.genre; const char *g = drum_genre(i); if (cell(3 + i, hnum(hash(2, g), me))) chip(10 + (i & 1) * 82, 56 + (i >> 1) * 33, 78, 29, &F16, g, me ? INK : CARD, me ? DARK : INK); }
    int top = clamp(d.style - 1, 0, n > 4 ? n - 4 : 0); for (int r = 0; r < 4; r++) { int i = top + r, has = i < n, me = i == d.style; const char *s = has ? drum_style(d.genre, i) : ""; if (!cell(12 + r, hnum(hash(3, s), me))) continue; int y = 56 + r * 33; if (!has) { box(180, y, 290, 29, BG); continue; } uint32_t k = me ? ORANGE : CARD; round_box(180, y, 290, 29, 4, k, BG); text(&F19, 192, y + 21, s, me ? DARK : INK, k, 270); }
    item_t t; for (int i = 0; i < 3; i++) {
        if (!i) dial(&t, "Tempo", d.bpm, 40, 250); else if (i == 1) dial(&t, "Volume", d.vol, 0, 100); else words(&t, "Follow patch", d.follow ? "Yes" : "No"); if (!cell(20 + i, item_hash(&t, 4))) continue; int x = 10 + i * 155; round_box(x, 221, 150, 40, 6, CARD, BG); to_knob(i, ORANGE); text(&F16, x + 10, 246, t.name, DIM, CARD, 0); cpy(a, t.val); text_right(&F23, x + 140, 249, a, i == 2 && !d.follow ? INK : ORANGE, CARD); }
    if (cell(24, 1)) { static const char *const h[] = { "PARA: style", "Press: next kind", "DRUM: play, stop", "Back" }; for (int i = 0; i < 4; i++) chip(10 + i * 116, 190, 111, 26, &F16, h[i], CARD, DIM); }
}
static int drums_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; drum_t d; drum_get(&d); int v = e->val;
    if (e->type == ENC) {
        if (!e->idx) { int s = d.style + v, n = drum_styles(d.genre); if (s >= 0 && s < n) drum_style_set(s); else { int g = wrap(d.genre + (v > 0 ? 1 : -1), GENRES); drum_genre_set(g); if (v < 0) drum_style_set(drum_styles(g) - 1); } }
        else if (e->idx == 1) drum_bpm_set(clamp(d.bpm + faster(v, 5), 40, 250)); else if (e->idx == 2) drum_vol_set(clamp(d.vol + faster(v, 5), 0, 100)); else drum_follow_set(v > 0); return 0;
    }
    if (e->type == KEY && e->idx == PARA) { if (e->act == CLICK) drum_genre_set(wrap(d.genre + 1, GENRES)); return 0; }
    if (e->type == KEY && e->idx == BACK && e->act == CLICK) { screen_go(SC_HOME, 0); return 0; }
    return 1;
}
int drums_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; enter(drums_event, 25); return 0; }
void drums_run(uint8_t *ctx) { (void)ctx; frame(draw_drums); }

/* ================ looper ================ */
typedef struct { uint8_t rec, play, post, longer, sync, autorec, pad[2]; } loop_t;
extern void loop_step(int back); extern int loop_layers(int *redo), loop_pending(void);                    /* our looper: ../engine/looper.c */
static int lpage, lwas, ltempo, ldrum, lclear;
static void clock_text(char *to, int ms) { int t = ms / 100; char *d = num(to, t / 600); *d++ = ':'; *d++ = (char)('0' + t / 100 % 6); *d++ = (char)('0' + t / 10 % 10); *d++ = '.'; *d++ = (char)('0' + t % 10); *d = 0; }
static void loop_max(const loop_t *l, char *to) { cpy(num(to, l->post ? l->longer ? 90 : 45 : l->longer ? 180 : 90), " s"); }
static void loop_item(int i, item_t *t) {
    loop_t l; loop_get(&l); char a[24]; if (!lpage) { if (!i) dial(t, "Record level", l.rec, 0, 100); else if (i == 1) words(t, "Place", l.post ? "After effects" : "Before effects"); else dial(t, "Play level", l.play, 0, 100); }
    else if (!i) { cpy(a, ""); loop_max(&l, a); cpy(a + len(a), l.longer ? "" : ", undo"); words(t, "Length", a); } else yes(t, i == 1 ? "With the drums" : "Start by playing", i == 1 ? l.sync : l.autorec, "On", "Off");
}
static void draw_loop(void) {
    static const char *const st[] = { "Empty", "Stopped", "Stopped", "Playing", "Recording", "Overdub" }; loop_t l; loop_get(&l); int s = clamp(loop_state(), 0, 5), armed = loop_armed(), wait = loop_pending(), redo, undo = loop_layers(&redo); char a[32], b[24]; page(180); uint32_t c = s == 4 || armed ? RED : s == 5 ? ORANGE : s == 3 ? GREEN : INK;
    const char *w = armed ? "Waiting for you" : wait ? "To the next beat" : st[s]; if (cell(1, hash(2, w))) { box(10, 8, 270, 44, BG); text(&F34, 10, 42, w, c, BG, 270); }
    int ms = loop_ms(), lm = loop_length(); cpy(a, ""); if (s) { clock_text(a, ms); if (s != 4) { cpy(a + len(a), " / "); clock_text(a + len(a), lm); } } if (cell(2, hash(3, a))) { box(284, 8, 186, 44, BG); text_right(&F28, 470, 41, a, INK, BG); }
    int x = s && lm > 0 ? (int)((float)ms / (float)lm * 460.f) : 0; x = clamp(x, 0, 460) & ~1; if (cell(3, hnum(hnum(4, x), s + 8 * armed))) { box(10, 56, 460, 12, CARD); if (x) box(10, 56, x, 12, c); }
    {   int free_ = !s || s == 4, left = (lm - ms) / 1000, few = s == 4 && left < 10; char *d = a;          /* empty or recording: the engine's length is all there is */
        if (free_) d = cpy(num(cpy(num(d, left), " of "), (lm + 500) / 1000), " s left"); else { d = cpy(d, loop_half() ? "Half speed" : ""); if (loop_back()) d = cpy(d, d != a ? ", backwards" : "Backwards"); if (d == a) { d = cpy(num(cpy(d, "Loop: "), (lm + 500) / 1000), " of "); loop_max(&l, d); } }
        if (cell(4, hnum(hash(5, a), few + 2 * free_))) { box(10, 72, 230, 28, BG); if (free_) text(&F23, 10, 93, a, few ? RED : INK, BG, 230); else text(&F19, 10, 92, a, DIM, BG, 230); } }
    { if (drum_on()) num(cpy(num(cpy(a, "Tempo: "), tempo_get()), " / Drums: "), drum_tempo_now()); else { label(b, patch_now()); cpy(num(cpy(cpy(cpy(a, "Patch "), b), ", "), tempo_get()), " BPM"); } if (cell(5, hash(6, a))) { box(250, 74, 220, 24, BG); text_right(&F19, 470, 92, a, DIM, BG); } }
    for (int i = 0; i < 3; i++) { item_t t; loop_item(i, &t); if (!cell(6 + i, item_hash(&t, 7))) continue; int X = 10 + i * 155; round_box(X, 102, 150, 62, 6, CARD, BG); text(&F16, X + 10, 122, t.name, DIM, CARD, 0); static const font_t *const f[] = { &F28, &F23, &F19 }; text(fit(t.val, 130, f, 3), X + 10, 152, t.val, INK, CARD, 134); if (t.kind == 1) { box(X + 60, 142, 80, 6, RAIL); box(X + 60, 142, (int)(t.b * 80), 6, ORANGE); } }
    static const char *const top[] = { "Banks", "Half", "Drums", "Tap", "Undo", 0, "Stop", "Leave" }, *const low[] = { "", "hold: backwards", "", "hold: tuner", "hold: redo", "", "hold: clear", "" }; static const char *const big[] = { "Record", "Play", "Play", "Overdub", "Play", "Play" };
    for (int i = 0; i < 8; i++) {
        const char *t = i == 5 ? big[s] : top[i]; int on = i == 5 ? 2 : i == 1 ? loop_half() || loop_back() : i == 2 ? drum_on() : 0, gone = i == 4 && !undo && !redo; if (!cell(10 + i, hnum(hash(8, t), on * 2 + gone + (i == 4 ? undo * 4 + redo * 64 : 0)))) continue; int X = 10 + (i & 3) * 116, y = 170 + (i >> 2) * 47; uint32_t k = on == 2 ? ORANGE : on ? BLUE : CARD, ink = on == 2 ? DARK : on ? NAVY : gone ? RAIL : INK; round_box(X, y, 112, 43, 4, k, BG);
        char un[12]; if (i == 4 && undo) { cpy(num(cpy(un, "Undo "), undo), ""); t = un; }
        if (low[i][0]) { text_mid(&F19, X, 112, y + 19, t, ink, k); text_mid(&F16, X, 112, y + 36, low[i], on ? ink : gone ? RAIL : DIM, k); } else text_mid(&F19, X, 112, y + 28, t, ink, k);
    }
}
static void loop_lamps(void) {                                                               /* the two switches that record and stop, by state, as on the original screen */
    int s = loop_state(), a = loop_armed(), key = s * 4 + a * 2 + loop_pending(); if (key != lwas) {
        lwas = key; int blink = key & 1, c = s == 0 ? a : s <= 2 ? 3 : s == 3 ? 2 : s == 4 ? 1 : 4, n = s == 0 ? (a ? 0xffff : 0) : s <= 2 ? 0xffff : blink ? 2 : 0, r = s == 0 ? (a ? 0x58 : 0) : s <= 2 ? 0x3c : blink ? 0x78 : 0; if (s || a || !lclear) { led(15, c, n, r); led(16, c, n, r); } lclear = 0;
    }
    int t = tempo_get(); if (t != ltempo) { ltempo = t; led(13, 4, 0xffff, t); } int d = drum_on(); if (d != ldrum) { ldrum = d; led(12, d ? 4 : 0, 0, 0); }
}
static int loop_event(uint8_t *ctx, const ev_t *e) {
    loop_t l; loop_get(&l); int v = e->val, on = v > 0, f = e->idx - FOOT, down = e->act == PRESS, click = e->act == CLICK, hold = e->act == HOLD;
    if (e->type == ENC) {
        if (!e->idx) { patch_select(wrap(patch_now() + faster(v, 2), 256)); return 0; }
        if (!lpage) { if (e->idx == 1) loop_rec_vol(clamp(l.rec + faster(v, 2), 0, 100)); else if (e->idx == 2) { loop_place_set(on); led(15, 0, 0, 0); led(16, 0, 0, 0); lwas = -1; } else loop_play_vol(clamp(l.play + faster(v, 2), 0, 100)); }
        else if (e->idx == 1) loop_long_set(on); else if (e->idx == 2) loop_sync_set(on); else { if (!on && l.autorec) loop_arm(0); loop_auto_set(on); } return 0;
    }
    if (e->type != KEY) return 1;
    if (e->idx == PARA) { if (click) lpage = !lpage; return 0; }
    if (e->idx == BACK && click) { screen_go(SC_HOME, 0); return 0; }
    if (e->idx >= 0x90) return 0;
    if (f < 0 || f > 7) return 1;
    switch (f) {
    case 0: if (down) { ctx[0xd] = 2; screen_go(SC_BANK, 0); } break;
    case 1: if (click) loop_half_set(!loop_half()); if (hold) loop_back_set(!loop_back()); break;
    case 2: if (click) drum_on_set(!drum_on()); break;
    case 3: if (down) tap(); if (hold) screen_go(SC_TUNER, 0); break;
    case 4: if (click || hold) { loop_step(click); led(14, 7, 9, 0xf0); } break;
    case 5: if (down) { int s = loop_state(); if (s == 1 || s == 2 || s == 4 || s == 5) loop_do(3); else if (l.autorec) loop_arm(1); else loop_do(s ? 5 : 4); } break;
    case 6: if (down) loop_do(1); if (hold && !loop_armed()) { lclear = 1; loop_do(0); led(15, 1, 9, 0xf0); led(16, 1, 9, 0xf0); } break;
    case 7: if (click || (e->act == RELEASE)) screen_go(SC_HOME, 0); break;
    }
    return 0;
}
int loop_create(uint8_t *ctx, void *arg) { (void)arg; ctx[0x17] = 1; lpage = 0; lwas = ltempo = ldrum = -1; lclear = 0; for (int i = 0; i < 8; i++) led(10 + i, i == 0 ? 1 : i == 1 ? 5 : 0, 0, 0); enter(loop_event, 25); return 0; }
void loop_run(uint8_t *ctx) { (void)ctx; loop_lamps(); frame(draw_loop); }

/* ================ MIDI control of other devices ================ */
static int mpage, mmsg, mexp;
typedef struct { uint8_t ch, cmd, data, pad; } msg_t;
static void msg_send(int pg9) { for (int i = 0; i < 3; i++) { msg_t m; midi_msg(pg9 * 3 + i, &m); midi_send(m.ch, m.cmd, m.data); } }
static void draw_midi(void) {
    char a[24], b[24]; page(190); head(1, "MIDI control", "of other devices"); int gone = 0;
    for (int i = 0; i < 9; i++) { int me = i == mpage; if (i < 8) { a[0] = (char)('1' + i); a[1] = 0; } else cpy(a, "Pedal"); if (cell(2 + i, (uint32_t)me + 1)) chip(10 + i * 48, 56, i < 8 ? 43 : 76, 32, &F19, a, me ? BLUE : CARD, me ? NAVY : INK); }
    for (int i = 0; i < 3; i++) {
        msg_t m; midi_msg(mpage * 3 + i, &m); int me = i == mmsg, y = 98 + i * 42; if (!cell(12 + i, hnum(hnum(3, m.ch | m.cmd << 8 | m.data << 16), me))) continue; uint32_t k = me ? INK : CARD, c = me ? DARK : INK, d = me ? RGB(0x3a3428) : DIM; round_box(10, y, 460, 38, 4, k, BG); gone = !m.ch;
        cpy(num(a, i + 1), ""); text(&F23, 20, y + 27, a, me ? DEEP : ORANGE, k, 0); text(&F19, 44, y + 26, "Channel", d, k, 0); if (gone) cpy(b, "Off"); else num(b, m.ch); text(&F23, 104, y + 27, b, gone ? d : c, k, 0);
        if (m.cmd < 128) num(cpy(b, "CC "), m.cmd); else cpy(b, "Program"); text(&F23, 200, y + 27, b, gone ? d : c, k, 0); text(&F19, 340, y + 26, "Value", d, k, 0); if (mpage == 8) cpy(b, "Pedal"); else num(b, m.data); text(&F23, 392, y + 27, b, gone ? d : c, k, 0);
    }
    hints(16, "Channel", "Command", "Value"); if (cell(17, 1)) for (int i = 0; i < 3; i++) to_knob(i, ORANGE); if (cell(18, 1)) text(&F16, 340, 38, "7 and 8 together: leave", DIM, BG, 130);
}
static int midi_leave(void) { static uint8_t a[4] = { 2 }; if (screen_before() == SC_SAVE) screen_go(SC_HOME, 0); else screen_back(a); return 0; }
static int midi_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; int f = e->idx - FOOT; msg_t m; if (e->type == ENC) {
        if (!e->idx) { mpage = wrap(mpage + (e->val > 0 ? 1 : -1), 9); mmsg = 0; return 0; } midi_msg(mpage * 3 + mmsg, &m); if (e->idx == 1) m.ch = (uint8_t)clamp(m.ch + e->val, 0, 16); else if (e->idx == 2) m.cmd = (uint8_t)clamp(m.cmd + faster(e->val, 5), 0, 128); else if (mpage == 8) return 0; else m.data = (uint8_t)clamp(m.data + faster(e->val, 5), 0, 127); midi_msg_set(mpage * 3 + mmsg, &m); return 0;
    }
    if (e->type == ADC) { if (e->idx != 7) return 1; if (mpage != 8) { mpage = 8; mmsg = 0; } mexp = e->val; int d = clamp((int)(exp_place(0, e->val) * 127.f), 0, 127); for (int i = 0; i < 3; i++) { midi_msg(24 + i, &m); m.data = (uint8_t)d; midi_send(m.ch, m.cmd, d); midi_msg_set(24 + i, &m); } return 0; }
    if (e->type != KEY) return 1;
    if (e->idx == PARA) { if (e->act == CLICK) mmsg = (mmsg + 1) % 3; return 0; }
    if (e->idx == 0x96) return midi_leave();
    if (e->idx >= 0x90) return 0;
    if (f < 0 || f > 7) return 1;
    if (e->act == CLICK) { if (mpage != f) { mpage = f; mmsg = 0; } msg_send(f); }
    return 0;
}
int midi_create(uint8_t *ctx, void *arg) { (void)arg; ctx[0x17] = 1; mpage = mmsg = 0; mexp = -1; for (int i = 0; i < 8; i++) led(10 + i, 6, 0, 0); enter(midi_event, 25); all_adc = 1; return 0; }
int midi_exit(uint8_t *ctx) { (void)ctx; if (mexp != -1) exp_apply(0, mexp); return leave(); }
void midi_run(uint8_t *ctx) { (void)ctx; frame(draw_midi); }

/* ================ start picture ================ */
static uint32_t st0; static float svol; static int slit;
static void draw_start(void) {
    page(200); if (cell(1, 1)) { /* name and words: the user's */
        int x = text(&F72, 15, 72, "Analog", INK, BG, 0); text(&F72, x, 72, "Refactored", ORANGE, BG, 0); text(&F28, 17, 108, "for the GP-200, by GreatMrE", INK, BG, 0);
        static const char *const say[] = { "100%", " bespoke firmware  ·  ", "100%", " bespoke effects  ·  ", "0%", " OEM code" }; x = 17; for (int i = 0; i < 6; i++) x = text(&F19, x, 150, say[i], i & 1 ? INK : ORANGE, BG, 0);
        text(&F19, 14, 254, "On the home screen, hold PARA: move blocks, FX loop", DIM, BG, 0); text_right(&F28, 466, 256, NAME_, INK, BG); }
    for (int i = 0; i < 11; i++) if (cell(2 + i, (uint32_t)(i < slit) + 1)) chip(10 + i * 42, 186, 38, 38, &F16, SLOTS[i], i < slit ? TINT[HUE(i)] : CARD, i < slit ? NAVY : SHADE[HUE(i)]);
}
static int start_event(uint8_t *ctx, const ev_t *e) { (void)ctx; if (e->type == ADC && e->idx == 0) svol = (float)e->val / 255.f; if (e->type == KEY && e->idx == 0x8a && e->act == HOLD) screen_go(0x13, 0); return 0; }          /* BACK and SAVE held: check.c */
int start_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; st0 = millis(); svol = -1; slit = 0; bind_all(); enter(start_event, 30); all_adc = 1; return 0; }
void start_run(uint8_t *ctx) { (void)ctx; int t = (int)(millis() - st0); slit = clamp(t / 280, 0, 11); frame(draw_start); if (t > 3600) screen_go(SC_HOME, 0); }
extern void exp_start(void);                                                                 /* ../engine/state.c */
int start_exit(uint8_t *ctx) { (void)ctx; exp_start(); engine_set(2); if (svol >= 0) master_set(svol); return leave(); }

static void more_register(void) {
    screen_register(SC_SETUP, (void *)setup_create, (void *)any_exit, (void *)setup_run); screen_register(SC_FEET, (void *)feet_create, (void *)feet_exit, (void *)feet_run); screen_register(SC_DRUMS, (void *)drums_create, (void *)any_exit, (void *)drums_run); screen_register(SC_LOOP, (void *)loop_create, (void *)any_exit, (void *)loop_run); screen_register(SC_GEQ, (void *)geq_create, (void *)any_exit, (void *)geq_run);
    screen_register(SC_CAL, (void *)cal_create, (void *)any_exit, (void *)cal_run); screen_register(SC_RESET, (void *)reset_create, (void *)any_exit, (void *)reset_run); screen_register(SC_MIDI, (void *)midi_create, (void *)midi_exit, (void *)midi_run);
}
