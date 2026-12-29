/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Our own boot loader for the GP-200 ("AR boot"). No code of the original's or NXP's. Two programs:
 *   the START (start.c, with chip.c and bus.c) lies at flash 0x2000 and is what the chip's ROM begins; it checks what is there and starts the firmware or the updater;
 *   the UPDATER (main.c and the rest), the recovery screen, lies in the flash twice, at 0x6000 and 0x13000. It runs from the code memory at 0 and needs no interrupt: everything is asked for in turn.
 *
 * CONTRACTS. Every function here has one, right above it; contracts.py refuses the build otherwise:
 *   needs:    what must hold when it is called. The caller's duty.
 *   gives:    what holds when it returns, and what it returns.
 *   touches:  memory, registers, flash it changes. Nothing else.
 *   fails:    what it does when something goes wrong; "never" when nothing can.
 * NEED(x) checks a `needs` while running, where breaking it could harm the pedal: the pedal then restarts into the updater instead of going on. */
#ifndef LOADER_H
#define LOADER_H
#include <stdint.h>
#define IO(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define IO16(a) (*(volatile uint16_t *)(uintptr_t)(a))
#define DSB() __asm volatile("dsb")
#define ISB() __asm volatile("isb")
#define NEED(x) do { if (!(x)) restart(STAY); } while (0)
enum { STAY = 0x5a5a5a5a, LEAVE = 0, SECTOR = 4096, PAGE = 256, IMAGE = 0x20000, W = 480, HGT = 272, FRAME = 0x81f00000,
       CCM = 0x400fc000, ANA = 0x400d8000, GPIO1 = 0x401b8000, GPIO2 = 0x401bc000, GPIO3 = 0x401c0000, SCS = 0xe000e000, FX = 0x402a8000, LUT = FX + 0x200,
       BOOT = 0x20000, SLOT_A = 0x6000, SLOT_B = 0x13000, SLOT = 0xd000, RECORD = 0x4000,    /* the boot loader's own 128 KB: the start below 0x4000, the pedal's record, the updater twice */
       WORD = 0x400a4000, TRIES = 0x400f8028, COUNT = 0x54520000, FALLS = 0x400f803c, FELL = 0x46410000,          /*0x400a4008 and 0x400a400c do not). TRIES counts the firmware's tries: COUNT + how many; FALLS the start's own that came to no end: FELL + how many */
       NOTED = 0x45544f4e, SEAL = 0x31584452, LEASH = 2, COUNTS = 4 };                                  /* "NOTE"; "RDX1" in vector 8 of a program: vector 9 is its CRC-32, vector 10 what it can: LEASH, it can turn the third watchdog off; COUNTS, it tells when it is up. Bit 1 is GP-200 Redux 0.9.1, which tells it to the wrong word: it is not counted */
enum { READ = 2, ENABLE = 3, STATUS = 4, ERASE = 6, WRITE = 10, NUMBER = 13 };               /* orders to the flash chip, by their place in the controller's table: the same places as the original's */
enum { OUT = 3, IN = 2, PLAIN = 0 };                                                         /* flash_do(): what goes over the bus */
enum { W_none, W_keys, W_asked, W_empty, W_damaged, W_tries, WHYS };                          /* why the updater runs */
typedef struct { uint32_t magic, why, tries, want, got, slot, guard, version, sum; } note_t; /* what the start tells the updater: why; tries so far; check sum the firmware should have and has; which copy of the updater; the chip's guard bits (status 1, 2, 3; bit 31: could not be set; bit 30: read on one line); the start's version */
#define NOTE (*(volatile note_t *)(uintptr_t)0x2027ff00)
typedef struct { uint8_t id; uint32_t at, most; } part_t;                                    /* a part of the firmware: its number in the messages, its place in the flash, the most it may hold */
/* chip.c */  void put(uint32_t a, uint32_t clear, uint32_t set); void waste(uint32_t us); __attribute__((noreturn)) void restart(uint32_t word); __attribute__((noreturn)) void rom(void); void watch(void); void alive(void); void leash(uint32_t ms); void calm(int held); void memory(void); void clocks(void); void pins(void); uint32_t panel(uint32_t lit); void display(void);
/* bus.c */  int flash_do(uint32_t seq, uint32_t at, int kind, void *data, uint32_t n); uint32_t crc_of(uint32_t crc, const void *from, uint32_t n); void flash_start(void);
/* flash.c */ int flash_read(uint32_t at, void *to, uint32_t n); int flash_erase(uint32_t at); int flash_write(uint32_t at, const void *from, uint32_t n); int flash_mark(void); int flash_program(uint32_t at, uint32_t room); int flash_own(void); void flash_number(uint8_t *to); int flash_crc(uint32_t at, uint32_t n, uint32_t *crc); const part_t *part_of(uint32_t id); const part_t *part_at(uint32_t at, uint32_t n);
/* usb.c */   void usb_start(void); void usb_turn(void); int usb_get(uint8_t *to, int room); int usb_send(const uint8_t *m, int n);
/* screen.c */ void screen_start(void); void screen_say(int text, int percent); void screen_why(uint32_t why);
/* update.c */ void update_start(void); void update_message(const uint8_t *m, int n); void update_note(void); int update_busy(void);
void *memcpy(void *, const void *, __SIZE_TYPE__); void *memset(void *, int, __SIZE_TYPE__);
#endif
