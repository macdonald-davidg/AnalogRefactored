/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* From switching on to the main loop: in place of the original main and app_init (0x21ed4, 0x1d784, 0x128b4, 0x166d8, 0x128a0) and their installer of the effect library (0x3e28). What is called here with v_ and a number is the chip's side: clocks, pins, cache, converters, USB, most of it NXP's. */
#include "core.h"
#include "engine.h"
extern uint32_t _bss, _end; void stores_open(void); void editor_poll(void), editor_push(void), to_updater(void), panel_start(void), display_on(int), ui_poll(void), loop_init(void); int e_midi(int port, const uint8_t *b, int n); void irq_clean(void);

/* the library: a sum, sizes, and for each of the eleven places a list of modules as distances from the start, which become addresses here. Effects behind our own program, which the boot loader has already copied, are there with their address (build/program.py) */
int install(void) {
    const uint32_t *f = (const uint32_t *)0x60500000; uint8_t *to = (uint8_t *)0x813ba000; for (int i = 0; i < SLOTS; i++) MODULE[i] = 0; LIB = 0; uint32_t n = f[1], sum = 0; if (n != f[5] * 4 + 0x18 || n > 0x1000) return -1;
    for (uint32_t i = 4; i < n; i++) sum += ((const uint8_t *)f)[i]; if (sum != f[0] || f[3] >= 0x200000) return -1;
    memcpy(to, f, f[3]); uint32_t *l = (uint32_t *)(void *)to; if (l[5] > SLOTS) l[5] = SLOTS; for (uint32_t s = 0; s < l[5]; s++) { l[6 + s] += (uint32_t)(uintptr_t)to; uint32_t *t = (uint32_t *)(uintptr_t)l[6 + s]; for (uint32_t i = 1; i <= t[0]; i++) if (t[i] < 0x200000) t[i] += (uint32_t)(uintptr_t)to; }
    LIB = to; return 0;
}
static void data(void) {
    static const uint32_t backlight[2] = { 2000, 50 }; v_pwm(2, backlight); flash_start(G.flash, 0); boot_guard(1); boot_why(); stores_open();
    if (!log_read(0, &G.s, sizeof G.s) || G.s.magic != 0x5aa5) { G.s.lang = 0; defaults(); for (int i = 0; i < 256; i++) G.record[i] = (int16_t)(i + 2); log_write(1, G.record, sizeof G.record); log_write(0, &G.s, sizeof G.s); }
    if (G.s.version != 4) { int p = G.s.patch; defaults(); G.s.patch = (uint16_t)(p < 256 ? p : 0); }          /* from firmware before 1.8.2: the patches stay, the settings start anew */
    log_read(1, G.record, sizeof G.record); memset(&G.now, 0, sizeof G - __builtin_offsetof(state_t, now) - sizeof G.flash); memset((void *)G.loaded, 255, SLOTS); G.follow = 1; G.hush = 1; G.pedal[0] = G.pedal[1] = 0; *(volatile float *)(0x2025fb70 + 0x2ec) = *(volatile float *)(0x2025fb70 + 0x2f0) = 0; settings_apply();
    if (!install()) G.length = *(uint32_t *)(void *)(LIB + 0x14); go(2, 1); if (G.s.patch > 255) G.s.patch = 0; patch_select(G.s.patch); v_usb_mode(G.s.usb_mode);
}
__attribute__((noreturn)) void boot(void) {
    for (uint32_t *p = &_bss; p < &_end; p++) *p = 0; volatile uint32_t *air = (volatile uint32_t *)0xe000ed0c; *air = (*air & 0xf8ff) | 0x5fa0500; irq_clean(); v_cache(); v_clocks(); v_pins(); v_timer(); v_wait(5); *(volatile uint32_t *)0x401bc000 |= 0x400000; display_on(0); v_wait(20);          /* v_pins put that pin low, it seems to be the display's reset: a panel wants a while of it, and a while after it */
    data(); loop_init(); panel_start(); v_uart(0, 0); audio_start(); display_on(1);
    for (;;) main_step();
}
void main_step(void) {
    ui_poll(); engine_apply(); settings_poll(); editor_poll(); editor_push(); uint8_t b[256]; if (v_uart_new(0)) { int n = v_uart_in(0, b, sizeof b); if (n > 0 && !looped(b, n)) e_midi(0, b, n); } boot_up();
}
