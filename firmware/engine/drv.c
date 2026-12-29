/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The chip's side, our own: clocks, caches, pins, timers, shift registers, knobs, display, backlight, MIDI socket, converters and their DMA. NXP i.MX RT1062; register names after NXP's reference manual and CMSIS-SVD file (both public).
 * No SDK code in here. What each register has to hold was read off the pedal's running firmware. */
#include "core.h"
#define IO(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define IO16(a) (*(volatile uint16_t *)(uintptr_t)(a))
#define IO8(a) (*(volatile uint8_t *)(uintptr_t)(a))
#define DSB() __asm volatile("dsb")
#define ISB() __asm volatile("isb")
/* What stops or changes clocks must not run from the SDRAM: its own clock (PFD 2 of the 528 MHz PLL) stops with them, and the next instruction may never come. Such code, its tables and all it calls lie in the chip's fast memory. */
#define INSIDE __attribute__((section(".fast2"), noinline))
#define INSIDE_TABLE __attribute__((section(".fast2t")))
#define JOINED static inline __attribute__((always_inline))
JOINED void put(uint32_t a, uint32_t clear, uint32_t set) { IO(a) = (IO(a) & ~clear) | set; }
static void set16(uint32_t a, uint32_t clear, uint32_t set) { IO16(a) = (uint16_t)((IO16(a) & ~clear) | set); }
enum { CCM = 0x400fc000, ANA = 0x400d8000, GPIO1 = 0x401b8000, GPIO2 = 0x401bc000, GPIO3 = 0x401c0000, DR = 0, GDIR = 4, PSR = 8, SCS = 0xe000e000, VAL = 0xe000e018, CORE_MHZ = 600, BUS_MHZ = 24 };

/* ---- interrupts and time ---- */
__attribute__((naked, section(".fast2"))) uint32_t v_lock(void) { __asm volatile("mrs r0, primask\n cpsid i\n bx lr"); }
__attribute__((naked, section(".fast2"))) void v_unlock(uint32_t was) { __asm volatile("msr primask, r0\n bx lr"); (void)was; }
static void irq_on(int n, int level) { IO8(SCS + 0x400 + (uint32_t)n) = (uint8_t)(level << 4); IO(SCS + 0x100 + 4 * ((uint32_t)n >> 5)) = 1u << (n & 31); }          /* 0 first, 15 last */
#define TURNS (*(volatile uint32_t *)0x2025e39c)                                             /* the counter is 24 bits wide and runs down: how often it went round, 28 ms each */
void irq_clean(void) { IO(SCS + 0x10) = 0; IO(0xe000ed04) = 1 << 25 | 1 << 27; for (uint32_t i = 0; i < 20; i += 4) { IO(SCS + 0x180 + i) = 0xffffffff; IO(SCS + 0x280 + i) = 0xffffffff; } DSB(); ISB(); }          /* whatever ran before us (the updater) may have left some on or waiting */
void irq_none(void) { uint32_t n = IO(0xe000ed04) & 0x1ff; if (n < 16) for (;;) { } n -= 16; IO(SCS + 0x180 + 4 * (n >> 5)) = 1u << (n & 31); DSB(); }          /* a fault stands still; an interrupt nobody asked for is turned off, and on it goes */
void irq_tick(void) { TURNS = TURNS + 1; }
void v_timer(void) { IO(SCS + 0x14) = 0xffffff; IO(SCS + 0x10) = 7; TURNS = 0; }
uint32_t millis(void) {
    uint32_t t, v; do { t = TURNS; v = IO(VAL); if (IO(0xe000ed04) >> 26 & 1 && v > 0x800000) t++; } while (IO(VAL) > v && TURNS == t); return (uint32_t)((((uint64_t)t << 24) + (0x1000000 - v)) / (CORE_MHZ * 1000u));          /* bit 26: it went round, and the interrupt has not counted yet */
}
static void cycles(uint32_t n) { uint32_t a = IO(VAL); while (((a - IO(VAL)) & 0xffffff) < n) { } }                       /* up to 16 million */
void v_wait(int ms) { while (ms-- > 0) cycles(CORE_MHZ * 1000u); }

/* ---- caches and what kind of memory lies where (MPU) ---- */
JOINED void ways(uint32_t op) { IO(0xe000ed84) = 0; DSB(); uint32_t id = IO(0xe000ed80), sets = id >> 13 & 0x7fff, w = id >> 3 & 0x3ff; for (uint32_t s = 0; s <= sets; s++) for (uint32_t k = 0; k <= w; k++) IO(op) = s << 5 | k << 30; DSB(); }
INSIDE void v_cache(void) {
    enum { CCR = 0xe000ed14, ICIALLU = 0xe000ef50, SHCSR = 0xe000ed24, MPU = 0xe000ed94 };
    /* region: start, size as a power of two, kind and rights */
    static const INSIDE_TABLE uint32_t R[9][2] = { { 0x00000000, 0x1310003f }, { 0x80000000, 0x0310003b }, { 0x60000000, 0x03080039 }, { 0x00000000, 0x03080039 }, { 0x20000000, 0x03080025 }, { 0x20200000, 0x030b0025 }, { 0x20200000, 0x0308001b }, { 0x80000000, 0x030b0031 }, { 0x81f00000, 0x03020027 } };          /* all closed; the memory windows; OCRAM cached but its first 16 KB, where the DMA writes; SDRAM cached but the pictures */
    DSB(); ISB(); put(CCR, 1 << 17, 0); IO(ICIALLU) = 0; DSB(); ISB(); IO(0xe000ed84) = 0; DSB(); put(CCR, 1 << 16, 0); ways(0xe000ef74); ISB(); __asm volatile("dmb"); put(SHCSR, 1 << 16, 0); put(MPU, 1, 0); DSB(); ISB();
    for (uint32_t i = 0; i < 9; i++) { IO(MPU + 8) = R[i][0] | 0x10 | i; IO(MPU + 12) = R[i][1]; } __asm volatile("dmb"); IO(MPU) = 5; put(SHCSR, 0, 1 << 16); DSB(); ISB();
    ways(0xe000ef60); put(CCR, 0, 1 << 16); DSB(); ISB(); IO(ICIALLU) = 0; DSB(); ISB(); put(CCR, 0, 1 << 17); DSB(); ISB();
}

/* ---- clocks: core 600 MHz, bus 150, sound 786.48 MHz to divide, display from the video PLL ---- */
JOINED void settled(void) { while (IO(CCM + 0x48) & 0x1002a) { } }                              /* dividers and switches that hand over by themselves */
JOINED void pll(uint32_t a, uint32_t clear, uint32_t set) { put(a, clear, set); while (!(IO(a) >> 31)) { } put(a, 1 << 16, 0); }          /* runs beside its bypass until it holds */
JOINED void pfd(uint32_t a, int n, uint32_t v) { uint32_t s = 8 * (uint32_t)n; uint32_t w = IO(a) & ~(0xbfu << s); IO(a) = w | 0x80u << s; IO(a) = w | v << s; }          /* 18 / v of the PLL */
INSIDE void v_clocks(void) {
    enum { CBCDR = CCM + 0x14, CBCMR = CCM + 0x18, CSCMR1 = CCM + 0x1c, CSCDR1 = CCM + 0x24, CS1CDR = CCM + 0x28, CS2CDR = CCM + 0x2c, CSCDR2 = CCM + 0x38, ARM = ANA, USB1 = ANA + 0x10, AUDIO = ANA + 0x70, VIDEO = ANA + 0xa0, MISC2 = ANA + 0x170 };
    uint32_t was = v_lock(); DSB(); put(0x402f0044, 0xf01f00, 8 << 20 | 11 << 8); put(0x402f0048, 0xff00, 11 << 8); DSB(); ISB();          /* the SDRAM is about to run at 198 MHz, the boot loader has set its waits for 164: 9 cycles from opening a row to closing it, 12 for a refresh, as its data sheet asks. Nothing may lead out of here until the clocks run again */
    put(CBCMR, 3 << 12, 1 << 12); put(CBCDR, 0, 1 << 25); settled();                         /* everything off the crystal while the PLLs change */
    put(0x4008000c, 0x1f, 0x13); for (int i = 0; i < 100000 && !(IO(0x40080000) >> 31); i++) { }                                                             /* core voltage 1.275 V, for 600 MHz */
    put(ARM, 3 << 14, 1 << 16); pll(ARM, 0x107f, 0x2000 | 100); put(USB1, 3 << 14, 1 << 16); pll(USB1, 0x1002 & ~0x1000u, 0x3040);
    put(AUDIO, 3 << 14, 1 << 16); IO(ANA + 0x80) = 77; IO(ANA + 0x90) = 100; put(MISC2, 0x808000, 0); pll(AUDIO, 0x107f, 0x102000 | 32);
    put(VIDEO, 3 << 14, 1 << 16); IO(ANA + 0xb0) = 0; IO(ANA + 0xc0) = 0; put(MISC2, 0xc0000000, 0xc0000000); pll(VIDEO, 0x107f, 0x82000 | 45);
    static const INSIDE_TABLE uint8_t P528[4] = { 27, 16, 24, 16 }, P480[4] = { 12, 16, 17, 19 }; for (int i = 0; i < 4; i++) pfd(ANA + 0x100, i, P528[i]); for (int i = 0; i < 4; i++) pfd(ANA + 0xf0, i, P480[i]);
    put(CCM + 0x10, 7, 1); settled(); put(CBCDR, 7 << 10, 0); settled(); put(CBCDR, 3 << 8, 3 << 8); put(CBCMR, 3 << 18, 3 << 18); settled(); put(CBCDR, 1 << 25, 0); settled();          /* core by 2, bus by 4, back onto the PLL */
    put(CSCMR1, 0x7f, 0x40); put(CSCMR1, 3 << 29, 2 << 29); put(CSCMR1, 7 << 23, 2 << 23); put(CSCDR1, 0x7f, 0);          /* timers from the crystal, flash, serial ports 80 MHz */
    put(CSCMR1, 3 << 10, 2 << 10); put(CS1CDR, 0x1ff, 0x3f); put(CSCMR1, 3 << 12, 2 << 12); put(CS2CDR, 0x1ff, 0x3f); put(CSCMR1, 3 << 14, 2 << 14); put(CS1CDR, 0x1ff << 16, 0x3f << 16);          /* sound ports */
    put(CSCDR2, 7 << 15, 2 << 15); put(CSCDR2, 7 << 12, 4 << 12); put(CBCMR, 7 << 23, 2 << 23);          /* display */
    for (uint32_t i = 0; i < 8; i++) IO(CCM + 0x68 + 4 * i) = 0xffffffff;                    /* every part of the chip gets its clock */
    for (volatile int i = 0; i < 3000; i++) { } DSB(); v_unlock(was); ISB();          /* some tens of microseconds for the SDRAM's clock to stand */
}

/* ---- pins ---- */
void v_pins(void) {
    enum { MUX = 0x401f8014, PAD = 0x401f8204, FORCE = 0x10, PULL = 0x1b0b0, FAST = 0x1b008, XBAR = 0x403bc000 };
    static const struct { uint8_t what, n; uint8_t pin[20]; uint32_t pad; } P[] = {
        { FORCE | 5, 11, { 111, 115, 96, 42, 43, 44, 116, 117, 67, 52, 62 }, PULL }, { FORCE | 5, 11, { 66, 65, 60, 69, 56, 61, 59, 68, 58, 64, 63 }, 0 },          /* general; the same for the ten analog inputs and one more, without pulls */
        { FORCE | 1, 4, { 110, 102, 103, 57 }, PULL }, { FORCE | 2, 2, { 55, 54 }, PULL }, { FORCE | 3, 6, { 105, 104, 108, 109, 106, 107 }, PULL }, { FORCE | 6, 1, { 53 }, PULL },          /* backlight, serial ports; the four knobs, through the crossbar */
        { 3, 4, { 72, 73, 71, 114 }, FAST }, { 5, 3, { 70, 112, 113 }, PULL }, { 0, 20, { 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 74, 75, 76, 77 }, FAST }, { 1, 6, { 118, 119, 120, 121, 122, 123 }, PULL } };          /* converters, display, flash */
    static const uint16_t IN[][2] = { { 0x460, 1 }, { 0x54c, 1 }, { 0x548, 1 }, { 0x610, 1 }, { 0x60c, 1 }, { 0x63c, 1 }, { 0x650, 0 }, { 0x61c, 1 }, { 0x620, 1 }, { 0x614, 1 }, { 0x618, 1 }, { 0x5a8, 1 }, { 0x5ac, 1 }, { 0x5a0, 0 }, { 0x4c8, 0 }, { 0x4a8, 0 }, { 0x4ac, 0 }, { 0x4b0, 0 }, { 0x4b4, 0 } };          /* where a part of the chip looks for its input */
    for (unsigned i = 0; i < sizeof P / sizeof *P; i++) for (int k = 0; k < P[i].n; k++) { IO(MUX + 4u * P[i].pin[k]) = P[i].what; IO(PAD + 4u * P[i].pin[k]) = P[i].pad; } for (unsigned i = 0; i < sizeof IN / sizeof *IN; i++) IO(0x401f8000u + IN[i][0]) = IN[i][1];
    static const struct { uint32_t port, used, out; } G_[] = { { GPIO3, 0x2003b, 0x33 }, { GPIO2, 0x400000, 0x400000 }, { GPIO1, 0x1fff4407, 0x12000403 } };          /* outputs start low */
    for (int i = 0; i < 3; i++) { uint32_t p = G_[i].port; put(p + 0x14, G_[i].used, 0); put(p + DR, G_[i].out, 0); put(p + GDIR, G_[i].used, G_[i].out); put(p + 0x1c, G_[i].used, 0); }
    put(GPIO1 + 0x10, 3 << 8, 3 << 8); put(0x400ac018, 0xf0000, 0);
    static const uint8_t X[][2] = { { 0x42, 3 }, { 0x43, 2 }, { 0x47, 0x17 }, { 0x48, 0x19 }, { 0x4c, 6 }, { 0x4d, 7 }, { 0x51, 4 }, { 0x52, 5 }, { 0x67, 0x38 }, { 0x68, 0x38 }, { 0x23, 1 }, { 0x24, 1 }, { 0x25, 1 }, { 0x26, 1 } };          /* crossbar: output, input. Knob pins to the four counters; a timer to the analog converter */
    for (unsigned i = 0; i < sizeof X / sizeof *X; i++) { uint32_t s = 8 * (X[i][0] & 1u); set16(XBAR + (X[i][0] & ~1u), 0xffu << s, (uint32_t)X[i][1] << s); }
}

/* ---- the shift registers: 48 outputs (lamps, display, input level) and 32 keys, on five pins ---- */
#define BOX ((volatile uint8_t *)0x2025e430)                                                 /* six bytes in, six out */
void v_out(int bit, int on) { if ((unsigned)bit > 47) return; volatile uint8_t *b = &BOX[6 + bit / 8]; uint8_t m = (uint8_t)(1 << (bit & 7)); *b = (uint8_t)(on ? *b | m : *b & ~m); }
void v_shift(void) {
    enum { CLOCK = 1, OUT = 2, LOAD = 1 << 4, SHOW = 1 << 5 };
    put(GPIO3, LOAD, 0); put(GPIO3, LOAD, 0); put(GPIO3, 0, LOAD);                          /* the keys are taken in */
    for (int i = 0; i < 6; i++) {
        uint32_t b = BOX[6 + i], in = 0; for (int k = 7; k >= 0; k--) { put(GPIO1, OUT, b >> k & 1 ? OUT : 0); in |= (IO(GPIO1 + PSR) >> 2 & 1) << k; put(GPIO1, 0, CLOCK); put(GPIO1, 0, CLOCK); put(GPIO1, CLOCK, 0); }          /* read before the clock goes up: that is when the chain moves on */ BOX[i] = (uint8_t)in; }
    put(GPIO3, 0, SHOW); put(GPIO3, 0, SHOW); put(GPIO3, SHOW, 0);                          /* and the outputs change together */
    uint32_t a = IO(GPIO1), c = IO(GPIO3); BOX[3] = (uint8_t)((a >> 22 & 1) << 1 | (a >> 16 & 1) | (c >> 3 & 1) << 4 | (c >> 17 & 1) << 5);          /* four keys have pins of their own */
}
int v_input(int type) { v_out(41, ~type & 1); v_out(42, ~type >> 1 & 1); v_shift(); return 0; }

/* ---- knobs that turn without end: the chip's counters ---- */
void v_enc_init(uint32_t base, const void *how) { (void)how; set16(base, 0xb776, 0); IO16(base + 2) = 0; set16(base + 0x1e, 0xba7, 0); IO16(base + 0x24) = 0xffff; IO16(base + 0x26) = 0xffff; IO16(base + 0x16) = 0; IO16(base + 0x18) = 0; }
void v_enc_load(uint32_t base) { set16(base, 0x8112, 0x800); }
uint32_t v_enc_at(uint32_t base) { uint32_t up = IO16(base + 0xe); return up << 16 | IO16(base + 0x14); }          /* reading the upper half holds the lower, and the difference since the last time */

/* ---- volume, amplifier knobs, pedals: eleven inputs, measured in turn ---- */
#define HELD ((volatile uint32_t *)0x20266728)                                               /* what counts, 1/16 of 0..255 */
static uint32_t mean_[11]; static uint8_t restless[11];
void v_adc_init(int n) {
    enum { ADC = 0x400c4000, ETC = 0x403b0000 }; (void)n; for (int i = 0; i < 11; i++) HELD[i] = mean_[i] = restless[i] = 0;
    IO(ADC + 0x44) = 0xe338; IO(ADC + 0x48) = 0x21; IO(ADC) = 0x10; IO(ADC + 4) = 0x10; IO(ADC + 0x44) = 0xc338; IO(ADC + 0x4c) = 2; IO(ADC + 0x48) = 0xa1; for (int i = 0; i < 1000000 && IO(ADC + 0x48) & 0x80 && !(IO(ADC + 0x4c) & 2); i++) { } (void)IO(ADC + 0x20); (void)IO(ADC + 0x24); IO(ADC + 0x44) = 0xe338;          /* 32 samples each; measures its own error first, and that result is taken away */
    put(ETC, 0x80000000, 0); IO(ETC) = 3; static const uint8_t PIN[11] = { 13, 12, 7, 0, 3, 8, 6, 15, 5, 11, 0 };
    for (uint32_t t = 0; t < 2; t++) { uint32_t b = ETC + 0x10 + 0x28 * t, m = t ? 3 : 8; IO(b) = (m - 1) << 8; IO(b + 4) = 0; for (uint32_t i = 0; i < m; i++) put(b + 8 + (i & ~1u) * 2, i & 1 ? 0x7fff0000 : 0x7fff, (0x1000u | (t ? 2u : 1u) << 4 | PIN[8 * t + i]) << (i & 1 ? 16 : 0)); }
}
int v_adc(int n) { return (unsigned)n < 11 ? (int)(HELD[n] >> 4 & 0xffff) : 0; }
int v_adc_moved(int n) {                                                                     /* smoothed; tells of a move of four steps at once, of a smaller one when it lasts */
    if ((unsigned)n > 10) return 0; uint32_t w = IO(0x403b0028u + 0x28 * ((uint32_t)n >> 3) + 4 * ((uint32_t)n >> 1 & 3)), raw = n & 1 ? w >> 16 : w & 0xfff, m = mean_[n] = (raw + 3 * mean_[n]) >> 2, h = HELD[n], d = m < h ? h - m : m - h;
    if (d < 16) { restless[n] = 0; return 0; } if (restless[n] < 21) { restless[n]++; if (d < 64) return 0; } HELD[n] = m; return 1;
}

/* ---- timers ---- */
static void (*pit_)(void), (*gpt_)(void);
void v_pit_init(int n) { enum { PIT = 0x40084000 }; (void)n; put(PIT, 3, 0); for (uint32_t i = 0; i < 4; i++) { IO(PIT + 0x108 + 16 * i) = 0; IO(PIT + 0x10c + 16 * i) = 1; } put(PIT, 2, 1); irq_on(122, 12); }
void v_pit_go(int n, uint32_t us, void *fn) { uint32_t t = 0x40084100 + 16 * (uint32_t)n; pit_ = (void (*)(void))fn; IO(t + 8) = 2; IO(t) = us * BUS_MHZ; IO(t + 12) = 1; IO(t + 8) = 3; }
void irq_pit(void) { for (uint32_t t = 0x4008410c; t < 0x4008414c; t += 16) if (IO(t) & 1) { IO(t) = 1; if (t == 0x4008410c && pit_) pit_(); } DSB(); }
void v_gpt_init(int n) { enum { GPT = 0x401ec000 }; (void)n; IO(GPT) = 0x4e; IO(GPT + 4) = 0; IO(GPT + 8) = IO(GPT + 8); IO(GPT + 12) = 0; }
int v_gpt_at(int n, uint32_t ticks) { (void)n; if (!ticks) return -1; IO(0x401ec010) = ticks; return 0; }
void v_gpt_go(int n, uint32_t us, void *fn) { enum { GPT = 0x401ec000 }; (void)n; gpt_ = (void (*)(void))fn; IO(GPT + 16) = us * BUS_MHZ; IO(GPT + 8) = IO(GPT + 8); IO(GPT + 12) = 1; put(GPT, 0, 1 << 29); put(GPT, 0, 1); irq_on(100, 4); }
void irq_gpt(void) { IO(0x401ec008) = IO(0x401ec008); if (gpt_) gpt_(); DSB(); }

/* ---- display: 480 * 272 points, read from memory by the chip; and its light ---- */
void v_lcd_init(uint32_t *buffer, int x) {
    enum { LCD = 0x402b8000, SET = 4, CLR = 8, HP = 4, HF = 8, HB = 43, VP = 4, VF = 8, VB = 12 }; (void)x; uint32_t at = (uint32_t)(uintptr_t)buffer;
    IO(LCD + CLR) = 0x40000000; if (!(IO(LCD) >> 31)) { IO(LCD + SET) = 0x80000000; while (!(IO(LCD) >> 30 & 1)) { } IO(LCD + CLR) = 0x40000000; } IO(LCD + CLR) = 0x80000000;          /* reset */
    IO(LCD) = 0xa0320; IO(LCD + 0x10) = 0x70000; IO(LCD + 0x30) = HGT << 16 | W; IO(LCD + 0x70) = 0x11300001; IO(LCD + 0x80) = 0x125; IO(LCD + 0x90) = 0x4020e; IO(LCD + 0xa0) = 0x29000b; IO(LCD + 0xb0) = 0x40000 | W;
    IO(LCD + 0x40) = at; IO(LCD + 0x50) = at; IO(LCD + 0x18) = 0x400f000; IO(LCD + 0x18) = 0x2000f00; irq_on(42, 12); IO(LCD + SET) = 0x20001;
}
void irq_lcd(void) { IO(0x402b8018) = IO(0x402b8010) & 0x2000f00; DSB(); }
void lcd_show(uint32_t *buffer) { IO(0x402b8050) = (uint32_t)(uintptr_t)buffer; }          /* from the next picture on */
enum { PWM = 0x403dc000, SM2 = PWM + 0xc0 };
int v_pwm(int ch, const uint32_t *how) {
    (void)ch; uint32_t half = 150000000u / 2 / how[0] / 2; set16(PWM + 0x18e, 0, 15); set16(SM2 + 4, 0xe33f, 0xa000); set16(SM2 + 6, 0xfc74, 0x410); set16(SM2 + 4, 0, 0x40);          /* by two; centred */
    for (uint32_t i = 0; i < 4; i++) { set16(PWM + 0x18c, 0x1000u << i, 0x100u << i); set16(PWM + 0x194, 1u << i, 0); set16(PWM + 0x18e, 0x1010u << i, 0); } set16(SM2 + 0x2c, 0, 15);
    IO16(SM2 + 2) = (uint16_t)-half; IO16(SM2 + 0xa) = 0; IO16(SM2 + 0xe) = (uint16_t)(half - 1); IO16(SM2 + 0x12) = 0; IO16(SM2 + 0x16) = 0; IO16(SM2 + 0x30) = 0; set16(SM2 + 0x22, 0x430, 0x400); set16(PWM + 0x180, 0, 0x400); set16(PWM + 0x188, 0, 4); set16(PWM + 0x188, 0, 0x400); return 0;
}
int v_light(int which, int percent) {
    (void)which; uint32_t on = ((uint32_t)IO16(SM2 + 0xe) + 1) * 2 * (((uint32_t)percent * 65535 + 50) / 100) / 65535 >> 1; set16(PWM + 0x188, 0, 0x40); IO16(SM2 + 0x12) = (uint16_t)-on; IO16(SM2 + 0x16) = (uint16_t)on; set16(PWM + 0x188, 0, 4); return 0;
}

/* ---- MIDI socket: 31250 bits a second ---- */
enum { UART = 0x40184000, RING_ = 256 }; static uint8_t din_in[RING_], din_out[RING_]; static volatile uint32_t in_put, in_got, out_put, out_got; static volatile uint8_t in_new;
int v_uart(void *port, const void *how) {
    (void)port; (void)how; in_put = in_got = out_put = out_got = in_new = 0; put(UART + 8, 0, 2); put(UART + 8, 2, 0); IO(UART + 0x10) = 0x1f000000 | 80000000 / 32 / 31250; IO(UART + 0x18) = 0; IO(UART + 0x2c) = 0; IO(UART + 0x28) = 0xc088; IO(UART + 0x14) = IO(UART + 0x14); put(UART + 0x18, 0, 0xc0000); put(UART + 0x18, 0, 0x300000); irq_on(20, 12); return 0;          /* 32 samples a bit; tells of a byte, and of quiet after bytes */
}
void irq_uart(void) {
    uint32_t c = IO(UART + 0x18), s = IO(UART + 0x14); IO(UART + 0x14) = s;
    if (s & c & 0x300000) for (uint32_t n = IO(UART + 0x2c) >> 24 & 7; n; n--) { uint8_t b = (uint8_t)IO(UART + 0x1c); if (in_put - in_got < RING_) { din_in[in_put % RING_] = b; in_put++; } } if (s & c & 0x100000) in_new = 1;
    if (s & c & 0x800000) { for (uint32_t room = 4 - (IO(UART + 0x2c) >> 8 & 7); room && out_got != out_put; room--) { IO(UART + 0x1c) = din_out[out_got % RING_]; out_got++; } if (out_got == out_put) put(UART + 0x18, 0x800000, 0); } DSB();
}
int v_uart_new(void *port) { (void)port; uint32_t w = v_lock(); int n = in_new; in_new = 0; v_unlock(w); return n; }
int v_uart_in(void *port, void *to, int room) { (void)port; int n = 0; while (n < room && in_got != in_put) { ((uint8_t *)to)[n++] = din_in[in_got % RING_]; __asm volatile("dmb"); in_got++; } return n; }
int v_din(void *port, const uint8_t *m, int n) { (void)port; int i = 0; uint32_t w = v_lock(); for (; i < n && out_put - out_got < RING_; i++) { din_out[out_put % RING_] = m[i]; out_put++; } put(UART + 0x18, 0, 0x800000); v_unlock(w); return i; }

/* ---- converters: Everest ES7243E or ES7243 (three, in), ES8156 (two, out). Their settings go over two pins ---- */
enum { SCL = 1 << 25, SDA = 1 << 10 };
static void sit(uint32_t us) { cycles(us * CORE_MHZ); }
static void wire(uint32_t pin, int on) { put(GPIO1, pin, on ? pin : 0); }
static void bus_start(void) { wire(SDA, 1); sit(1); wire(SCL, 1); sit(2); wire(SDA, 0); sit(2); wire(SCL, 0); sit(1); }
static void bus_stop(void) { wire(SDA, 0); sit(1); wire(SCL, 1); sit(2); wire(SDA, 1); sit(2); }
static int bus_byte(uint32_t b) { for (int i = 7; i >= 0; i--) { sit(1); wire(SDA, (int)(b >> i & 1)); sit(1); wire(SCL, 1); sit(2); wire(SCL, 0); } sit(2); put(GPIO1 + GDIR, SDA, 0); DSB(); wire(SCL, 1); sit(2); int no = (IO(GPIO1 + DR) & SDA) != 0; wire(SCL, 0); put(GPIO1 + GDIR, 0, SDA); return no; }
int v_there(void *bus, int at) { (void)bus; bus_start(); int no = bus_byte((uint32_t)at & 0xfe); bus_stop(); return no ? -1 : 0; }
static void tell_(uint32_t at, uint32_t reg, uint32_t v) { bus_start(); if (!bus_byte(at) && !bus_byte(reg)) bus_byte(v); bus_stop(); }
static void codecs(void) {
    static const uint8_t E[][2] = { { 1, 0x3a }, { 0, 0x80 }, { 4, 2 }, { 4, 0 }, { 0xf9, 1 }, { 0, 0x1e }, { 1, 0 }, { 2, 0 }, { 3, 0x20 }, { 0xd, 0x30 }, { 0xf9, 0 }, { 4, 2 }, { 4, 0 }, { 5, 0 }, { 6, 7 }, { 7, 1 }, { 8, 0xff }, { 9, 0xc5 }, { 0xa, 0x81 }, { 0xb, 0 }, { 0xe, 0xbf }, { 0xf, 0xa0 },
        { 0x10, 0x18 }, { 0x11, 0x16 }, { 0x14, 0xc }, { 0x15, 0xd }, { 0x17, 2 }, { 0x18, 0x26 }, { 0x19, 0x77 }, { 0x1a, 0xf4 }, { 0x1b, 0x66 }, { 0x1c, 0x44 }, { 0x1e, 0 }, { 0x1f, 0xc }, { 0x20, 0x10 }, { 0x21, 0x10 } }, LAST[][2] = { { 1, 0x3a }, { 0x16, 0x3f }, { 0x16, 0 } };          /* master clock 512 times the sampling rate, 32 bits */
    static const uint8_t A[][2] = { { 5, 0x1b }, { 6, 0x10 }, { 1, 0 }, { 2, 0x10 }, { 3, 4 }, { 4, 2 }, { 0xd, 0xa0 }, { 8, 0x11 }, { 7, 0xc0 }, { 9, 0 }, { 6, 0 }, { 5, 0x13 } }, B[][2] = { { 6, 0 }, { 5, 0x1b }, { 1, 0 }, { 7, 0xc0 }, { 9, 0 }, { 0xd, 0xa0 }, { 8, 0x11 }, { 5, 0x13 } };
#define ALL_(t) for (unsigned k = 0; k < sizeof t / 2; k++) tell_(at, t[k][0], t[k][1])
    if (!v_there(0, 0x2a)) { static const uint8_t AT[3] = { 0x2a, 0x28, 0x2c }; for (int i = 0; i < 3; i++) { uint32_t at = AT[i]; ALL_(E); tell_(at, 0, i ? 0x80 : 0xc0); ALL_(LAST); } }          /* the first gives the clock */
    else if (!v_there(0, 0x24)) { static const uint8_t AT[3] = { 0x24, 0x26, 0x22 }; for (int i = 0; i < 3; i++) { uint32_t at = AT[i]; tell_(at, 0, i ? 0x21 : 0x23); if (i) ALL_(B); else ALL_(A); } }
}

/* ---- the sound's way in and out: SAI1, a clock from the converters, and two DMA channels that go round for ever ---- */
enum { SAI = 0x40384000, DMA = 0x400e8000, SOUND = 0x2025e024, IN_ = 0x20200e5c, OUT_ = IN_ + 0xc00 };          /* SOUND: what the audio interrupt is told: +0x24 the block that came, +0x28 the one to fill */
static void channel(uint32_t n, uint32_t source, uint32_t from, uint32_t from_step, uint32_t from_back, uint32_t to, uint32_t to_step, uint32_t to_back, uint32_t words) {
    uint32_t t = DMA + 0x1000 + 32 * n, m = 0x400ec000 + 4 * n; IO(m) = (IO(m) & 0x80) | source; put(m, 0, 0x80000000); IO8(DMA + 0x1c) = (uint8_t)n; IO8(DMA + 0x1e) = (uint8_t)n; IO8(DMA + 0x1f) = (uint8_t)n; IO16(t + 0x1c) = 0;
    IO(t) = from; IO16(t + 4) = (uint16_t)from_step; IO16(t + 6) = 0x202; IO(t + 8) = 4; IO(t + 12) = from_back; IO(t + 16) = to; IO16(t + 20) = (uint16_t)to_step; IO16(t + 22) = (uint16_t)words; IO(t + 24) = to_back; IO16(t + 30) = (uint16_t)words; IO16(t + 28) = 6;          /* interrupts at the half and at the end */
    IO8(DMA + 0x1b) = (uint8_t)n;
}
void irq_dma(void) {
    uint32_t who = IO(DMA + 0x24); if (who & 1) { IO8(DMA + 0x1f) = 0; int end = IO16(DMA + 0x101c) >> 7 & 1; IO(SOUND + 0x24) = IN_ + (end ? 0x600 : 0); IO(0xe000ed04) = 1 << 28; if (end) IO8(DMA + 0x1c) = 0; }          /* a block of 64 frames is in: the audio interrupt may start */
    if (who >> 16 & 1) { IO8(DMA + 0x1f) = 16; int end = IO16(DMA + 0x121c) >> 7 & 1; IO(SOUND + 0x28) = OUT_ + (end ? 0x400 : 0); if (end) IO8(DMA + 0x1c) = 16; } DSB();
}
int audio_start(void) {
    enum { TX = SAI + 8, RX = SAI + 0x88 }; memset((void *)IN_, 0, 0x1400); for (uint32_t i = 0; i < 9; i++) IO(SOUND + 4 * i) = 0; IO(SOUND + 0x24) = IN_; IO(SOUND + 0x28) = OUT_;
    IO8(0xe000ed22) = 0x80;                                                                 /* the audio interrupt gives way to all others */
    put(GPIO1 + GDIR, 0, SCL | SDA); wire(SCL, 1); wire(SDA, 1); put(GPIO1, 0, 1 << 28); put(GPIO3, 0, 1); put(GPIO3, 0, 2); sit(4);          /* pins that choose the converters' addresses */
    codecs();
    static const uint32_t PIN[9][2] = { { 0x401f812c, 3 }, { 0x401f8594, 1 }, { 0x401f831c, 0x1b008 }, { 0x401f81d4, 3 }, { 0x401f8598, 0 }, { 0x401f83c4, 0x1b008 }, { 0x401f81d8, 3 }, { 0x401f859c, 0 }, { 0x401f83c8, 0x1b008 } }; for (int i = 0; i < 9; i++) IO(PIN[i][0]) = PIN[i][1];          /* now they carry sound */
    tell_(0x10, 0x13, 0x10); tell_(0x12, 0x13, 0x10);                                       /* output converters */
    IO(DMA + 0xc) = 0; IO(DMA + 0x24) = 0xffffffff; IO(DMA + 0x2c) = 0xffffffff; put(DMA, 0xd6, 0x82); irq_on(0, 0);
    channel(0, 0x13, SAI + 0xa0, 0, 0, IN_, 4, (uint32_t)-0xc00, 0x300); channel(16, 0x14, OUT_, 4, (uint32_t)-0x800, SAI + 0x20, 0, 0, 0x200);
    IO(TX) = 0; IO(RX) = 0; IO(TX) = 0x3000000; IO(TX) = 0x2000000; IO(RX) = 0x3000000; IO(RX) = 0x2000000;          /* reset both sides */
    static const uint32_t WAY[2][6] = { { 2, 0x2000000, 0x30000, 0x18011f1a, 0x1f1f1f00, 0 }, { 0, 0x42000000, 0x70000, 0x18011f1a, 0x1f1f1f00, 0 } };          /* two words of 32 bits a frame, one bit late (I2S), high bit first; two lines out, three in; the receiving side runs with the sending one */
    for (uint32_t i = 0; i < 2; i++) { uint32_t b = i ? RX : TX; IO(b + 4) = WAY[i][0]; IO(b + 8) = WAY[i][1]; IO(b + 12) = WAY[i][2]; IO(b + 16) = WAY[i][3]; IO(b + 20) = WAY[i][4]; IO(b + 0x58) = WAY[i][5]; }
    for (int i = 0; i < 8; i++) { IO(SAI + 0x20) = 0; IO(SAI + 0x24) = 0; }                 /* a start in silence */
    put(RX, 0, 1); put(TX, 0, 1); put(TX, 0, 0x80000000); put(RX, 0, 0x80000000); put(RX, 0, 0x40000); put(TX, 0, 0x40000); return 0;
}
