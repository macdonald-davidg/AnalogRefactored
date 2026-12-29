/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Start and main loop of our updater. */
#include "loader.h"
extern uint32_t _bss[], _bss_end[], _shared[], _shared_end[];
static uint8_t msg_[4800];                                                                   /* one message; the longest, a sector, has 4703 bytes */

/* The C compiler's copy and fill.
 * needs:   n bytes at both places, not overlapping.
 * gives:   d.
 * touches: n bytes at d.
 * fails:   never. */
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }

/* needs:   n bytes at d.
 * gives:   d, all n bytes c.
 * touches: those bytes.
 * fails:   never. */
void *memset(void *d, int c, __SIZE_TYPE__ n) { volatile char *a = d; while (n--) *a++ = (char)c; return d; }

/* Any fault, and any interrupt although none is on.
 * needs:   nothing.
 * gives:   does not return: a restart into the updater, which begins anew.
 * touches: see restart().
 * fails:   never. */
__attribute__((used, noreturn)) static void fault(void) { restart(STAY); }

/* Collects the computer's bytes into messages.
 * needs:   usb_start(), update_start().
 * gives:   each complete message (f0 .. f7) that has come is carried out, in order, however it was cut into packets.
 * touches: msg_; what update_message() touches.
 * fails:   a message with a byte above 7f in it, or longer than any we know, is thrown away up to the next f0. */
static void listen(void) {
    static int n; uint8_t b[PAGE + 128]; int k = usb_get(b, sizeof b); for (int i = 0; i < k; i++) { uint8_t c = b[i];
        if (c == 0xf0) { msg_[0] = c; n = 1; } else if (!n) { } else if (c == 0xf7) { msg_[n] = c; int m = n + 1; n = 0; update_message(msg_, m); } else if (c > 0x7f || n >= (int)sizeof msg_ - 1) n = 0; else msg_[n++] = c; }
}

/* BACK held for two seconds: out of the updater without the switch.
 * needs:   pins(), display().
 * gives:   returns at once when the key is up, or while an installation is under way. Held for two seconds: does not return, the start decides anew, and what is not whole does not start.
 * touches: the shift registers (the display's output stays on); see restart(). The computer waits that long.
 * fails:   never. */
static void leave(void) { for (int i = 0; i < 100; i++) { if (update_busy() || !(panel(43) >> 10 & 1)) return; alive(); waste(10000); }          /* a turn of waste() takes two cycles here, so this is 20 ms (the user measured about 4 s with 20000, 2026-12-27) */ restart(LEAVE); }

/* The updater, from its first instruction in C.
 * needs:   the stack; our code and constants at 0 in the code memory.
 * gives:   does not return: for ever one round after another: the watchdog, USB, messages, now and then the keys.
 * touches: everything the parts above touch.
 * fails:   a fault restarts it, and so does the watchdog when a round takes over 10 seconds. */
__attribute__((used, noreturn)) static void run(void) {
    memory(); for (uint32_t *p = _bss; p < _bss_end; p++) *(volatile uint32_t *)p = 0; for (uint32_t *p = _shared; p < _shared_end; p++) *(volatile uint32_t *)p = 0;
    clocks(); pins(); flash_start(); screen_start(); display(); update_start(); update_note(); usb_start(); watch(); for (uint32_t i = 1;; i++) { alive(); usb_turn(); listen(); if (!(i & 4095)) leave(); }
}

/* The first instruction: interrupts off, the stack at its place whatever ran before.
 * needs:   nothing.
 * gives:   goes on in run().
 * touches: the stack pointer.
 * fails:   never. */
__attribute__((used, naked, noreturn)) static void start(void) { __asm volatile("cpsid i\n ldr r0, =0x20008000\n msr msp, r0\n b run\n .ltorg"); }

/* What the processor and the first part look for: stack, start, the faults. No interrupt is ever let through, so the table ends here; an interrupt that came all the same would find a fault. */
__attribute__((section(".vectors"), used)) void (*const VECTORS[16])(void) = { (void (*)(void))0x20008000, start, fault, fault, fault, fault, fault, fault, fault, fault, fault, fault, fault, fault, fault, fault };
