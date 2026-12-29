/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The pedal on USB, our own: a high speed device with sound in and out (USB Audio Class 2) and MIDI. NXP i.MX RT1062, first USB controller; register names after NXP's reference manual, requests after the USB 2.0, Audio 2.0 and MIDI 1.0
 * specifications. No SDK code in here. What the pedal says of itself (numbers, names, layout of its sound lanes) is what it said before, so that the computer's driver knows it.
 * Only what this pedal needs: four endpoints, one transfer at a time on each. 0 control; 1 sound, a packet every 125 us each way; 3 MIDI. */
enum { UB = 0x402e0000, CMD_ = UB + 0x140, USTS = UB + 0x144, UINT = UB + 0x148, UADDR = UB + 0x154, ULIST = UB + 0x158, UPORT = UB + 0x184, OTGSC = UB + 0x1a4, UMODE = UB + 0x1a8, USETUP = UB + 0x1ac, UPRIME = UB + 0x1b0, UFLUSH = UB + 0x1b4, UREADY = UB + 0x1b8, UDONE = UB + 0x1bc, UCTRL = UB + 0x1c0, PHY = 0x400d9000,
       OUT0, IN0, OUT1, IN1, OUT3 = OUT0 + 6, IN3, CONTROL = 0, ISO = 1, BULK = 2, DEFAULT = 0, ADDRESSED = 1, CONFIGURED = 2 };
/* the controller reads and writes these by itself: they lie in memory that is not cached (v_cache, region 6) */
typedef volatile struct { uint32_t cap, now, next, info, page[5], x, setup[2], pad[4]; } uqh_t; typedef volatile struct { uint32_t next, info, page[5], pad; } utd_t;
#define QH ((uqh_t *)0x20200800)
#define TD ((utd_t *)0x20200c00)
#define FROM_PC 0x2020225cu
#define TO_PC 0x2020235cu
#define SMALL ((volatile uint8_t *)0x2020245cu)                                              /* 20 bytes: what comes with a request */
#define MIDI_OUT 0x20202470u
#define MIDI_IN 0x20202670u
#define ANSWER ((volatile uint8_t *)0x20202870u)                                             /* 512 bytes: descriptors and values on their way out */
#define ON (*(volatile uint8_t *)0x2025e4ba)
static struct { uint8_t legacy, up, state, config, alt[4], reset, want; volatile uint8_t busy[8]; uint32_t at[8]; uint16_t len[8]; uint8_t rq[8]; uint16_t mids, midn; uint32_t midat, midr; struct { uint8_t mute, x; uint16_t vol; } rec[7], play[5]; } us;

/* ---- one transfer ---- */
#define BIT(q) (1u << (((q) >> 1) + ((q) & 1) * 16))
INSIDE static void usb_go(int q, uint32_t at, uint32_t n) {                                  /* q: endpoint * 2, + 1 towards the computer */
    if (us.busy[q]) return; us.busy[q] = 1; us.at[q] = at; us.len[q] = (uint16_t)n; utd_t *t = TD + q; uint32_t b = BIT(q);
    t->next = 1; t->info = n << 16 | 0x8080; t->page[0] = at; for (uint32_t i = 1; i < 5; i++) t->page[i] = (at & ~0xfffu) + i * 0x1000;
    QH[q].next = (uint32_t)(uintptr_t)t; QH[q].info = 0; DSB(); IO(UPRIME) = b; for (int i = 0; i < 1000 && IO(UPRIME) & b; i++) { }          /* a new request takes the place of what waits on endpoint 0: then it is not taken, and usb_request clears up */
}
static void usb_flush(uint32_t b) { for (int i = 0; i < 100 && (IO(UPRIME) | IO(UREADY)) & b; i++) { IO(UFLUSH) = b; for (int k = 0; k < 1000 && IO(UFLUSH) & b; k++) { } } }
static void usb_close(int q) { usb_flush(BIT(q)); IO(UDONE) = BIT(q); us.busy[q] = 0; put(UCTRL + 4u * (uint32_t)(q >> 1), q & 1 ? 0x8d0000 : 0x8d, 0); QH[q].next = 1; QH[q].info = 0; }
static void usb_open(int q, uint32_t kind, uint32_t most) {
    if (q > 1) usb_close(q); else { usb_flush(BIT(q)); us.busy[q] = 0; } QH[q].cap = most << 16 | 1u << 29 | (kind == ISO ? 1u << 30 : 0) | (q < 2 ? 1u << 15 : 0); QH[q].next = 1; QH[q].info = 0;          /* no empty packet of its own accord; one packet each 125 us; tells of requests */
    uint32_t s = q & 1 ? 16 : 0; put(UCTRL + 4u * (uint32_t)(q >> 1), 0, (0xc0 | kind << 2) << s);
}

/* ---- sound: two rings between here and engine/frame.c (its RING): ready, number of the packet; place and count of the four lanes from the computer; of the six to it ---- */
#define RING ((volatile int16_t *)0x2025e484)
#define READY_ (*(volatile uint8_t *)0x2025e484)
#define TURN_ (*(volatile uint8_t *)0x2025e485)
#define PLAY_AT RING[1]
#define PLAY_N RING[2]
#define REC_AT RING[3]
#define REC_N RING[4]
INSIDE static void usb_sound_out(void) {                                                     /* the next packet to the computer: 5 or 6 frames, 5.5 or (when enough waits) 5.5625 on average; the converters make 5.5125 */
    int t = TURN_, frames = 5 + (t & 1) + (READY_ && t == 14); TURN_ = (uint8_t)(t >= 14 ? 0 : t + 1); const volatile int32_t *b = (const volatile int32_t *)0x202668b4; int have = REC_N, n = 6 * frames; if (n > have) n = have / 6 * 6;
    int at = REC_AT - have; if (at < 0) at += 0x300; REC_N = (int16_t)(have - n); int alt = us.alt[1] + (us.legacy ? 0 : 1); uint32_t bytes = 0;
    if (alt == 1) { volatile int32_t *o = (volatile int32_t *)TO_PC; for (int i = 0; i < n; i += 6) { *o++ = b[at]; *o++ = b[at + 1]; if ((at += 6) >= 0x300) at = 0; } bytes = (uint32_t)(n / 6 * 8); }
    else if (alt == 2) { volatile int16_t *o = (volatile int16_t *)TO_PC; for (int i = 0; i < n; i++) { *o++ = (int16_t)(b[at] / 65535); if (++at >= 0x300) at = 0; } bytes = 2u * (uint32_t)n; }
    else { volatile int32_t *o = (volatile int32_t *)TO_PC; for (int i = 0; i < n; i++) { *o++ = b[at]; if (++at >= 0x300) at = 0; } bytes = 4u * (uint32_t)n; }
    usb_go(3, TO_PC, bytes);
}
INSIDE static void usb_sound_in(uint32_t bytes) {                                            /* a packet from it */
    int alt = us.alt[2] + (us.legacy ? 0 : 1), n = (int)(alt == 3 ? bytes >> 4 : bytes >> 3) * 4, at = PLAY_AT, have = PLAY_N + n; volatile int32_t *b = (volatile int32_t *)0x202674b4; PLAY_AT = (int16_t)((at + n) & 0x1ff); PLAY_N = (int16_t)(have > 0x200 ? 0x200 : have);
    const volatile int32_t *w = (const volatile int32_t *)FROM_PC; const volatile uint16_t *h = (const volatile uint16_t *)FROM_PC;
    for (int i = 0; i < n; i++, at = (at + 1) & 0x1ff) b[at] = alt == 1 ? (i & 3) < 2 ? *w++ : 0 : alt == 2 ? (int32_t)((uint32_t)*h++ << 16) : *w++;
    usb_go(2, FROM_PC, 256);
}
static void usb_sound(int face, int alt) {                                                   /* face 1 to the computer, 2 from it; alt 0: silent */
    int q = face == 1 ? 3 : 2; if (!alt) { usb_close(q); return; } float *g = (float *)(face == 1 ? 0x2026688c : 0x202668a4); for (int i = 0; i < (face == 1 ? 6 : 4); i++) g[i] = 0;          /* from silence, no click */
    usb_open(q, ISO, 256); if (face == 1) { READY_ = 0; TURN_ = 0; usb_go(3, TO_PC, 0); } else usb_go(2, FROM_PC, 256);
}
static void usb_gains(void) {                                                                /* the computer's volume knobs, 0..100 for all and for each lane */
    float *r = (float *)0x2025e490, *p = (float *)0x2025e4a8; for (int i = 0; i < 6; i++) r[i] = us.rec[0].mute || us.rec[i + 1].mute ? 0 : (float)us.rec[0].vol / 100.f * ((float)us.rec[i + 1].vol / 100.f);
    for (int i = 0; i < 4; i++) p[i] = us.play[0].mute || us.play[i + 1].mute ? 0 : (float)us.play[0].vol / 100.f * ((float)us.play[i + 1].vol / 100.f);
}

/* ---- MIDI: four bytes a message; the editor's records come and go this way too ---- */
static void midi_ready(void) { us.mids = us.midn = 0; us.midat = MIDI_OUT; us.midr = MIDI_IN; usb_open(7, BULK, 512); usb_open(6, BULK, 512); usb_go(6, MIDI_IN, 512); }
int v_usb_on(void) { return ON; }
int v_usb_in(void *to, int room) {                                                           /* nowhere to put it: how much waits */
    uint32_t w = v_lock(); int n = us.midn; if (to) { n = room < 1 ? 0 : n > room ? room : n; if (n) { memcpy(to, (const void *)(uintptr_t)us.midr, (uint32_t)n); us.midr += (uint32_t)n; if (!(us.midn = (uint16_t)(us.midn - n))) { us.midr = MIDI_IN; usb_go(6, MIDI_IN, 512); } } } v_unlock(w); return n;
}
int v_usb_out(const void *m, int n) {                                                        /* nothing to send: how much room there is */
    if (!us.up) return 0; uint32_t w = v_lock(); int room = (int)(MIDI_OUT + 512 - (us.midat + us.mids)); if (!m) n = room; else if (n < 1 || n > room) n = 0;
    else { memcpy((void *)(uintptr_t)(us.midat + us.mids), m, (uint32_t)n); int idle = !us.mids; us.mids = (uint16_t)(us.mids + n); if (idle) usb_go(7, us.midat, (uint32_t)n); } v_unlock(w); return n;
}
static void midi_sent(uint32_t n) { if (n < us.mids) { us.mids = (uint16_t)(us.mids - n); us.midat += n; usb_go(7, us.midat, us.mids); } else { us.mids = 0; us.midat = MIDI_OUT; } }

/* ---- what the pedal says of itself ---- */
#define W_(x) (x) & 255, (x) >> 8
#define L_(x) W_((x) & 0xffff), W_((uint32_t)(x) >> 16)
#define FACE(n, alt, ends, class, sub, proto, name) 9, 4, n, alt, ends, class, sub, proto, name
#define LANES(n) (n), L_(0)                                                                  /* how many, none with a place in the room */
#define STREAM(face, alt, plug, lanes, size, bits, end, sync) FACE(face, alt, 1, 1, 2, 0x20, 0), 16, 0x24, 1, plug, 0, 1, L_(1), LANES(lanes), 0, 6, 0x24, 2, 1, size, bits, 7, 5, end, sync, W_(256), 1, 8, 0x25, 1, 0, 0, 2, W_(0)          /* PCM; a packet of up to 256 bytes each 125 us */
#define SOUND_HEAD(all) 8, 11, 0, 3, 1, 0, 0x20, 0, FACE(0, 0, 0, 1, 1, 0x20, 5), 9, 0x24, 1, W_(0x200), 8, W_(all), 0, 8, 0x24, 10, 0x11, 3, 7, 0, 0
#define PLUG_IN(id, kind, clock, lanes) 17, 0x24, 2, id, W_(kind), 0, clock, LANES(lanes), 0, W_(0), 0
#define PLUG_OUT(id, kind, from, clock) 12, 0x24, 3, id, W_(kind), 0, from, clock, W_(0), 0
static const uint8_t DEVICE[18] = { 18, 1, W_(0x200), 0xef, 2, 1, 64, W_(0x84ef), W_(0x2a), W_(0x101), 1, 2, 3, 1 }, QUALIFIER[10] = { 10, 6, W_(0x200), 0xef, 2, 1, 64, 0, 0 };
static const uint8_t LAYOUT[437] = { 9, 2, W_(437), 4, 1, 4, 0x80, 50,
    SOUND_HEAD(135), PLUG_IN(8, 0x201, 0x11, 6), 34, 0x24, 6, 9, 8, L_(15), L_(15), L_(15), L_(15), L_(15), L_(15), L_(15), 0, PLUG_OUT(10, 0x101, 9, 0x11), PLUG_IN(11, 0x101, 0x11, 4), 26, 0x24, 6, 12, 11, L_(15), L_(15), L_(15), L_(15), L_(15), 0, PLUG_OUT(13, 0x301, 12, 0x11),          /* guitar and effects with their volumes to the computer, the computer to the outputs */
    FACE(1, 0, 0, 1, 2, 0x20, 0), STREAM(1, 1, 10, 6, 2, 16, 0x81, 0x25), STREAM(1, 2, 10, 6, 4, 24, 0x81, 0x25), FACE(2, 0, 0, 1, 2, 0x20, 0), STREAM(2, 1, 11, 4, 2, 16, 1, 5), STREAM(2, 2, 11, 4, 4, 24, 1, 5),
    FACE(3, 0, 2, 1, 3, 0, 6), 7, 0x24, 1, W_(0x100), W_(65), 6, 0x24, 2, 1, 1, 0, 6, 0x24, 2, 2, 2, 0, 9, 0x24, 3, 1, 3, 1, 2, 1, 0, 9, 0x24, 3, 2, 4, 1, 1, 1, 0, 9, 5, 3, 2, W_(512), 0, 0, 0, 5, 0x25, 1, 1, 1, 9, 5, 0x83, 2, W_(512), 0, 0, 0, 5, 0x25, 1, 1, 3 };
static const uint8_t LEGACY[247] = { 9, 2, W_(247), 3, 1, 4, 0x80, 50,                       /* for programs that know nothing but stereo; without MIDI */
    SOUND_HEAD(111), PLUG_IN(8, 0x201, 0x11, 2), 18, 0x24, 6, 9, 8, L_(15), L_(15), L_(15), 0, PLUG_OUT(10, 0x101, 9, 0x11), PLUG_IN(11, 0x101, 0x11, 2), 18, 0x24, 6, 12, 11, L_(15), L_(15), L_(15), 0, PLUG_OUT(13, 0x301, 12, 0x11),
    FACE(1, 0, 0, 1, 2, 0x20, 0), STREAM(1, 1, 10, 2, 4, 24, 0x81, 0x25), FACE(2, 0, 0, 1, 2, 0x20, 0), STREAM(2, 1, 11, 2, 4, 24, 1, 5) };
static const char *const NAME[6] = { "AnalogRefactored", "GP-200", "20220118", "GP-200 HS Config", "GP-200 Audio", "GP-200 MIDI" };

/* ---- requests of the computer. Each gives the length of its answer (0: just yes), -1 no ---- */
static int give_(const void *from, int n) { for (int i = 0; i < n; i++) ANSWER[i] = ((const uint8_t *)from)[i]; return n; }
static int describe(int kind, int i, int language) {
    if (kind == 1) return give_(DEVICE, sizeof DEVICE); if (kind == 2) return us.legacy ? give_(LEGACY, sizeof LEGACY) : give_(LAYOUT, sizeof LAYOUT); if (kind == 6) return give_(QUALIFIER, sizeof QUALIFIER); if (kind != 3 || i > 6) return -1;
    if (!i) { static const uint8_t ENGLISH[4] = { 4, 3, W_(0x409) }; return give_(ENGLISH, 4); } if (language != 0x409) return -1; const char *s = NAME[i - 1]; int n = 2; for (; *s; s++) { ANSWER[n++] = (uint8_t)*s; ANSWER[n++] = 0; } ANSWER[0] = (uint8_t)n; ANSWER[1] = 3; return n;
}
static void usb_silent(void) { for (int f = 1; f < 3; f++) { us.alt[f] = 0; usb_close(f == 1 ? 3 : 2); } }
static int usb_standard(const uint8_t *r) {
    int v = r[2] | r[3] << 8, x = r[4] | r[5] << 8, who = r[0] & 31, q = (x & 15) * 2 + (x >> 7 & 1);
    switch (r[1]) {
    case 0: { if (us.state == DEFAULT || who > 2 || (who == 2 && q > 7)) return -1; ANSWER[0] = !who ? 1 : who == 1 ? 0 : IO(UCTRL + 4u * (uint32_t)(q >> 1)) >> (q & 1 ? 16 : 0) & 1; ANSWER[1] = 0; return 2; }          /* fed from its own supply; endpoint halted */
    case 1: case 3: if (us.state == DEFAULT || who != 2 || v || q < 2 || q > 7) return -1;    /* halt an endpoint, or set it going again from the start */
        if (r[1] == 3) put(UCTRL + 4u * (uint32_t)(q >> 1), 0, q & 1 ? 0x10000 : 1);
        else { usb_flush(BIT(q)); put(UCTRL + 4u * (uint32_t)(q >> 1), q & 1 ? 0x10000 : 1, q & 1 ? 0x400000 : 0x40); if (us.busy[q]) { us.busy[q] = 0; usb_go(q, us.at[q], us.len[q]); } } return 0;
    case 5: if (us.state == CONFIGURED) return -1; IO(UADDR) = (uint32_t)(v & 127) << 25 | 1u << 24; us.state = v ? ADDRESSED : DEFAULT; return 0;          /* counts after this request */
    case 6: return describe(r[3], r[2], x);
    case 8: if (us.state == DEFAULT) return -1; ANSWER[0] = us.config; return 1;
    case 9: if (us.state == DEFAULT || v > 1) return -1; usb_silent(); us.config = (uint8_t)v; us.state = v ? CONFIGURED : ADDRESSED; if (v) midi_ready(); ON = v != 0; return 0;          /* packets are counted from the start again */
    case 10: if (us.state != CONFIGURED || x > 3) return -1; ANSWER[0] = us.alt[x]; return 1;
    case 11: if (us.state != CONFIGURED || x > (us.legacy ? 2 : 3) || v > (x == 1 || x == 2 ? us.legacy ? 1 : 2 : 0)) return -1; us.alt[x] = (uint8_t)v; if (x == 1 || x == 2) usb_sound(x, v); return 0;
    } return -1;
}
static int usb_volume(const uint8_t *r, const volatile uint8_t *data) {                      /* a feature unit or the clock; data: what came along */
    int what = r[5], kind = r[3], i = r[2]; if (what == 0x11) { static const uint8_t RATE[14] = { W_(1), L_(44100), L_(44100), L_(0) }; if (r[1] == 2 && !data) return give_(RATE, 14); if (r[1] != 1) return -1; if (data) return kind == 1 ? 0 : -1; if (kind == 1) return give_(RATE + 2, 4); ANSWER[0] = 1; return kind == 2 ? 1 : -1; }          /* 44100 and nothing else */
    if (what != 9 && what != 12) return -1; if (r[1] == 2 && !data) { static const uint8_t RANGE[8] = { W_(1), W_(1), W_(100), W_(1) }; return give_(RANGE, 8); }
    if (r[1] != 1 || i > (what == 9 ? 6 : 4) || (kind != 1 && kind != 2)) return -1; if (!data) { ANSWER[0] = what == 9 ? kind == 1 ? us.rec[i].mute : (uint8_t)us.rec[i].vol : kind == 1 ? us.play[i].mute : (uint8_t)us.play[i].vol; ANSWER[1] = kind == 1 ? 0 : (uint8_t)((what == 9 ? us.rec[i].vol : us.play[i].vol) >> 8); return kind; }
    if (kind == 1) { if (what == 9) us.rec[i].mute = data[0]; else us.play[i].mute = data[0]; } else { uint16_t v = (uint16_t)(data[0] | data[1] << 8); if (what == 9) us.rec[i].vol = v; else us.play[i].vol = v; } usb_gains(); return 0;
}
static void usb_answer(int n) {
    int most = us.rq[6] | us.rq[7] << 8; if (n < 0) { put(UCTRL, 0, 0x10001); return; }       /* refused; the next request lifts it */
    if (n > most) n = most; int fill = us.rq[0] & 0x80 && n && !(n & 63) && n < most; QH[1].cap = (QH[1].cap & ~(1u << 29)) | (fill ? 0 : 1u << 29); usb_go(1, (uint32_t)(uintptr_t)ANSWER, (uint32_t)n); if (us.rq[0] & 0x80) usb_go(0, (uint32_t)(uintptr_t)SMALL, 0);          /* shorter than asked for, and full packets: an empty one tells the end */
}
static void usb_request(void) {
    IO(USETUP) = 1; uint32_t s[2]; do { put(CMD_, 0, 0x2000); s[0] = QH[0].setup[0]; s[1] = QH[0].setup[1]; } while (!(IO(CMD_) & 0x2000)); put(CMD_, 0x2000, 0); usb_flush(0x10001); IO(UDONE) = 0x10001; us.busy[0] = us.busy[1] = 0; memcpy(us.rq, s, 8); us.want = 0;          /* read again if another came meanwhile */
    int n = us.rq[6] | us.rq[7] << 8, kind = us.rq[0] & 0x60; if (!kind) usb_answer(usb_standard(us.rq)); else if (kind != 0x20) usb_answer(-1); else if (us.rq[0] & 0x80) usb_answer(usb_volume(us.rq, 0)); else if (n < 1 || n > 8) usb_answer(-1); else { us.want = 1; usb_go(0, (uint32_t)(uintptr_t)SMALL, (uint32_t)n); }
}

/* ---- start, loss and return of the connection ---- */
static void usb_fresh(void) {                                                                /* as after a reset by the computer: no address, only requests and MIDI's endpoints */
    ON = 0; us.state = DEFAULT; us.config = us.want = 0; for (int q = 2; q < 8; q++) usb_close(q); for (int i = 0; i < 4; i++) us.alt[i] = 0; IO(UADDR) = 0; usb_open(0, CONTROL, 64); usb_open(1, CONTROL, 64); midi_ready();
}
INSIDE void irq_usb(void) {
    uint32_t c = IO(OTGSC); if (c & 1 << 19) { IO(OTGSC) = c; if (!(c & 1 << 11)) ON = 0; }  /* the cable's voltage came or went */
    uint32_t s = IO(USTS) & IO(UINT); IO(USTS) = s;
    if (s & 0x40) { IO(USETUP) = IO(USETUP); IO(UDONE) = IO(UDONE); for (int i = 0; i < 1000; i++) { IO(UFLUSH) = 0xff00ff; if (!(IO(UPRIME) & 0xff00ff)) break; } if (IO(UPORT) & 0x100) us.reset = 1; else usb_fresh(); }
    if (s & 1) {
        if (IO(USETUP) & 1) usb_request();
        uint32_t d = IO(UDONE); IO(UDONE) = d;
        for (int q = 0; q < 8; q++) if (d & BIT(q) && us.busy[q]) {
            for (int i = 0; i < 200 && TD[q].info & 0x80; i++) { } if (TD[q].info & 0x80) continue;
            uint32_t n = us.len[q] - (TD[q].info >> 16 & 0x7fff); us.busy[q] = 0;
            if (q == 3) usb_sound_out(); else if (q == 2) usb_sound_in(n); else if (q == 7) midi_sent(n); else if (q == 6) { if (n) { us.midr = MIDI_IN; us.midn = (uint16_t)n; } else usb_go(6, MIDI_IN, 512); } else if (!q && us.want) { us.want = 0; usb_answer(usb_volume(us.rq, SMALL)); } }
    }
    if (s & 4 && !(IO(UPORT) & 0x100) && us.reset) { us.reset = 0; usb_fresh(); } DSB();
}
int v_usb_mode(int legacy) {
    if (us.up) { IO(SCS + 0x180 + 12) = 1u << 17; IO(UINT) = 0; put(CMD_, 1, 0); put(CMD_, 0, 2); DSB(); } us.legacy = legacy != 0; us.up = 0; ON = 0;          /* off the bus: the computer sees another device come */
    if (!us.rec[0].vol) { for (int i = 0; i < 7; i++) us.rec[i].vol = 100; for (int i = 0; i < 5; i++) us.play[i].vol = 100; usb_gains(); }
    put(ANA + 0x10, 0, 0x40); put(PHY + 0x30, 0x80000000, 0); put(PHY + 0x30, 0x40000000, 0); IO(PHY) = 0; put(PHY + 0x30, 0, 0x18c000);          /* the transceiver: clock, out of reset, all of it on, slow devices too */
    put(CCM + 0x80, 0, 3); put(CMD_, 0, 2); v_wait(2); put(ANA + 0x120, 0x1f00, 0x1701); IO(ANA + 0x1b4) = 0x180000; put(PHY + 0x30, 0, 0x4000); put(PHY + 0x30, 0, 0x8000); IO(PHY) = 0; put(PHY + 0x10, 0xf0f0f, 0x6060c);          /* its 3 V, no charger wanted, strength of the signal */
    put(CMD_, 0, 2); for (int i = 0; i < 1000000 && IO(CMD_) & 2; i++) { } put(UMODE, 3, 0); put(UMODE, 0, 2);          /* a device, not a host */
    for (int q = 0; q < 16; q++) { QH[q].cap = 64 << 16; QH[q].next = 1; QH[q].info = 0; } for (int q = 0; q < 8; q++) us.busy[q] = 0; put(CMD_, 0xff0000, 0); put(UMODE, 0, 8); put(UMODE, 4, 0); IO(ULIST) = (uint32_t)(uintptr_t)QH; IO(UADDR) = 0; put(OTGSC, 0xffff0000, 1 << 27); IO(UINT) = 0x47; us.up = 1;          /* interrupts at once */
    irq_on(113, 4); put(CMD_, 0, 1); return 1;
}
