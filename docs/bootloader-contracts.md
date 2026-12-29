# Contracts of our boot loader

Written by `firmware/loader/contracts.py` from the source; change them there. needs: the caller's duty. gives: what holds afterwards. touches: all it changes. fails: what it does when something goes wrong.

## bus.c

### `int flash_do(uint32_t seq, uint32_t at, int kind, void *data, uint32_t n)`

One command to the flash chip.

- **needs**: seq a filled place of the table; n <= 256 and `data` that large, unless kind is PLAIN.

- **gives**: 0 and, for IN, n bytes at `data`; the bus is free again.

- **touches**: FlexSPI; the chip as the command says; `data` for IN.

- **fails**: -1 when the controller reports an error or nothing happens for about 20 ms; `data` is then worth nothing.

### `uint32_t crc_of(uint32_t crc, const void *from, uint32_t n)`

CRC-32 as everybody has it (zip, Ethernet), continued.

- **needs**: n bytes at `from`; crc 0 to begin, else what the last call gave.

- **gives**: the CRC of all so far.

- **touches**: nothing.

- **fails**: never.

### `void flash_start(void)`

Sets up the controller for the chip.

- **needs**: its pins set, its clock running; to run from the code memory: the flash window is gone for a moment.

- **gives**: the table of commands and the timing in place; the processor's window reads by order 6b on four lines. Order 0b stands at place 0, where the ROM has its own.

- **touches**: FlexSPI, all of its settings.

- **fails**: never by itself; a chip that does not answer shows at the first command.

## chip.c

### `void put(uint32_t a, uint32_t clear, uint32_t set)`

Changes some bits of a 32 bit register.

- **needs**: a register that may be read and written, aligned to 4.

- **gives**: the bits of `clear` are 0 and those of `set` are 1; `set` wins; all others as before.

- **touches**: that register.

- **fails**: never.

### `void waste(uint32_t us)`

Waits.

- **needs**: the core at 600 MHz or slower, us below 7 million.

- **gives**: at least `us` microseconds have gone by: a turn of the loop takes one of the core's cycles at the least, mostly two.

- **touches**: nothing.

- **fails**: never.

### `__attribute__((noreturn)) void restart(uint32_t word)`

Restarts the pedal.

- **needs**: nothing; may be called from anywhere, also after a fault.

- **gives**: does not return. The word at 0x400a4000 tells the boot loader's first part: STAY, back into the updater; LEAVE, on to the firmware if there is one.

- **touches**: the word at 0x400a4000, the reset register.

- **fails**: never: tries until the restart comes.

### `void watch(void)`

The watchdog: from now on the pedal restarts by itself when alive() stays away.

- **needs**: calm(), which has turned the watchdogs off; to be called once: it cannot be turned off again but by a restart.

- **gives**: a restart after 10.5 seconds without alive(). The start mark decides what comes up then: the updater, if an update was under way.

- **touches**: WDOG1.

- **fails**: never.

### `void alive(void)`

Tells the watchdog that all is well.

- **needs**: nothing; does no harm while the watchdog is off.

- **gives**: 10.5 seconds more.

- **touches**: WDOG1.

- **fails**: never.

### `void leash(uint32_t ms)`

Sets the third watchdog (RTWDOG) anew.

- **needs**: interrupts off; its last setting older than 2.5 of its clocks, 80 microseconds (NXP's manual, 58.4).

- **gives**: ms 0: it is off; else a restart after ms, up to 500,000, unless it is set anew. It may be set anew at any time.

- **touches**: RTWDOG.

- **fails**: each wait ends after a while: then the old setting stands. Without the waits it does (seen on the pedal, 2026-12-27: it could not be turned off).

### `void calm(int held)`

The core as after a reset: watchdogs and caches off, nothing held back in them, whatever ran before us.

- **needs**: interrupts off. held 0 or 1.

- **gives**: both caches written back, empty and off; SysTick off; floating point on; WDOG1 and WDOG2 off. The third watchdog, RTWDOG: off when held is 0; when it is 1 it is not touched (the start sets it next).

- **touches**: CCR, cache commands, CPACR, SysTick, the watchdogs.

- **fails**: never.

### `void memory(void)`

The updater's kinds of memory: nothing cached, everything closed but what it needs.

- **needs**: to run from the code memory; interrupts off.

- **gives**: calm(); the memory map open for code memory, work memory, OCRAM, SDRAM, flash and registers only; vectors at 0.

- **touches**: see calm(); MPU, VTOR.

- **fails**: never.

### `__attribute__((noreturn)) void rom(void)`

Leaves everything to the chip's ROM: its USB downloader, to which a computer can give a program for the RAM (rescue/sdp.cs). The call as NXP's manual has it (9.13.3).

- **needs**: nothing; may be called from any state.

- **gives**: does not return. The computer sees a new device, 1fc9:0135, a second later.

- **touches**: USB, display and all interrupts stop; caches written back and off; memory map open.

- **fails**: a restart when the ROM's table is not where it is known to be.

### `void clocks(void)`

The display's clock, 9 MHz, from the video PLL; clock for every part we use. The core, the SDRAM and the flash stay as the first part and the chip's ROM have set them: their waits fit those clocks.

- **needs**: the crystal running (always, once the ROM has started us).

- **gives**: LCDIF at 1080 / 8 / 15 MHz.

- **touches**: PLL_VIDEO, MISC2, CSCDR2, CBCMR (display bits only), CCGR0..7.

- **fails**: a PLL that does not hold within about 10 ms is used as it is: the screen may stay dark, the rest works.

### `void pins(void)`

The pins we use: display, its reset, shift registers. The flash's and the SDRAM's are the ROM's.

- **needs**: clocks().

- **gives**: 20 display pins, GPIO1.0 .1 and GPIO3.4 .5, GPIO2.22 as outputs, low; GPIO1.2 as input.

- **touches**: their settings in IOMUXC, GPIO1, GPIO2, GPIO3.

- **fails**: never.

### `uint32_t panel(uint32_t lit)`

One round of the shift registers: the 48 outputs are set, one on and all others off, and the keys are read.

- **needs**: the pins (pins(), or the start's own); any number.

- **gives**: the outputs change together; output `lit` is on, none for 48 and more. Returns the first 32 inputs, a bit each, 1 for a key that is down, by their number in the scan (10 BACK; 14, 16 and 19 the three for the updater).

- **touches**: GPIO1, GPIO3.

- **fails**: never; without the registers it reads what the open pin says.

### `void display(void)`

The display shows the frame at FRAME from now on.

- **needs**: clocks(), pins(); W * HGT words at FRAME drawn already, or noise is seen.

- **gives**: 480 x 272, 32 bits a point (00RRGGBB), about 58 pictures a second, without interrupts.

- **touches**: LCDIF, output 43 of the shift registers.

- **fails**: a controller that does not leave its reset within about 10 ms is set up all the same.

## flash.c

### `const part_t *part_of(uint32_t id)`

A part of the firmware by its number.

- **needs**: nothing.

- **gives**: the part, or 0 when there is none of that number.

- **touches**: nothing.

- **fails**: never.

### `const part_t *part_at(uint32_t at, uint32_t n)`

The part a stretch of flash lies in.

- **needs**: nothing.

- **gives**: the part that holds all n bytes from `at` on; 0 when none does, also for n = 0 and sums that overflow. So the boot loader's place and the user's patches are never in a part.

- **touches**: nothing.

- **fails**: never.

### `static int ready(void)`

Waits until the chip has done what it was told.

- **needs**: flash_start().

- **gives**: 0 when the chip is ready.

- **touches**: nothing in the chip.

- **fails**: -1 after about 100,000 questions (over 0.5 s; a sector takes 0.4 s at the most by its data sheet) or on an error of the bus.

### `int flash_read(uint32_t at, void *to, uint32_t n)`

Reads from the chip itself.

- **needs**: flash_start(); at + n within the 8 MB.

- **gives**: 0 and the n bytes at `to`.

- **touches**: `to`.

- **fails**: -1; `to` is then worth nothing.

### `int flash_erase(uint32_t at)`

Clears one sector, unless it is clear already.

- **needs**: flash_start(); `at` on a sector's start, inside a part. Checked: NEED.

- **gives**: 0 and 4096 bytes of ff, read back.

- **touches**: that sector.

- **fails**: -1 when the chip does not answer or a byte is not ff afterwards; the sector's content is then unknown.

### `static int pages(uint32_t at, const uint8_t *from, uint32_t n)`

Writes the pages of a stretch and reads each back.

- **needs**: flash_start(); the stretch checked by the caller; cleared before.

- **gives**: 0 when every byte in the flash equals `from`.

- **touches**: exactly those n bytes of the flash.

- **fails**: -1 at the first page that does not answer or differs; pages before it are written.

### `int flash_write(uint32_t at, const void *from, uint32_t n)`

Writes into a part of the firmware.

- **needs**: the stretch inside one part (checked: NEED), cleared before; the start mark's four bytes are not among it unless they are ff.

- **gives**: 0 when the flash holds the n bytes, read back.

- **touches**: exactly those bytes.

- **fails**: -1, see pages().

### `int flash_mark(void)`

Sets the start mark: from now on the firmware is started.

- **needs**: the whole firmware in the flash, and checked. The caller's duty; this function only looks that there is a program: the eight bytes free, a vector table's stack and start in their places.

- **gives**: 0 and 5a5a5a5a at 0x20000.

- **touches**: those four bytes.

- **fails**: -1 when there is no program or the mark cannot be read back; without a mark the updater starts next time.

### `void flash_number(uint8_t *to)`

The chip's own number.

- **needs**: flash_start(); 8 bytes at `to`.

- **gives**: the number, zeros if it cannot be had.

- **touches**: `to`.

- **fails**: zeros.

### `int flash_crc(uint32_t at, uint32_t n, uint32_t *crc)`

CRC-32 of a stretch of the flash.

- **needs**: flash_start(); the stretch within the 8 MB.

- **gives**: 0 and the CRC.

- **touches**: crc; keeps the watchdog quiet: 2 MB take a while.

- **fails**: -1 when it cannot be read; *crc is then worth nothing.

### `int flash_program(uint32_t at, uint32_t room)`

What stands at a program's place, read from the chip: the same question the start asks before it runs it (start.c, fetch()).

- **needs**: flash_start(); at: IMAGE, SLOT_A or SLOT_B; room: how much belongs to it.

- **gives**: 0 no program, 1 one without a check sum of ours, 2 whole, -1 damaged.

- **touches**: nothing; keeps the watchdog quiet.

- **fails**: 0 when the flash cannot be read.

### `int flash_own(void)`

Is the start itself, the flash's first 16 KB, as it was built? Its sum stands at their end.

- **needs**: flash_start().

- **gives**: 2 whole, -1 damaged, 1 when it is not ours (the original's has no sum).

- **touches**: nothing.

- **fails**: -1 when the flash cannot be read.

## main.c

### `void *memcpy(void *d, const void *s, __SIZE_TYPE__ n)`

The C compiler's copy and fill.

- **needs**: n bytes at both places, not overlapping.

- **gives**: d.

- **touches**: n bytes at d.

- **fails**: never.

### `void *memset(void *d, int c, __SIZE_TYPE__ n)`

- **needs**: n bytes at d.

- **gives**: d, all n bytes c.

- **touches**: those bytes.

- **fails**: never.

### `__attribute__((used, noreturn)) static void fault(void)`

Any fault, and any interrupt although none is on.

- **needs**: nothing.

- **gives**: does not return: a restart into the updater, which begins anew.

- **touches**: see restart().

- **fails**: never.

### `static void listen(void)`

Collects the computer's bytes into messages.

- **needs**: usb_start(), update_start().

- **gives**: each complete message (f0 .. f7) that has come is carried out, in order, however it was cut into packets.

- **touches**: msg_; what update_message() touches.

- **fails**: a message with a byte above 7f in it, or longer than any we know, is thrown away up to the next f0.

### `static void leave(void)`

BACK held for two seconds: out of the updater without the switch.

- **needs**: pins(), display().

- **gives**: returns at once when the key is up, or while an installation is under way. Held for two seconds: does not return, the start decides anew, and what is not whole does not start.

- **touches**: the shift registers (the display's output stays on); see restart(). The computer waits that long.

- **fails**: never.

### `__attribute__((used, noreturn)) static void run(void)`

The updater, from its first instruction in C.

- **needs**: the stack; our code and constants at 0 in the code memory.

- **gives**: does not return: for ever one round after another: the watchdog, USB, messages, now and then the keys.

- **touches**: everything the parts above touch.

- **fails**: a fault restarts it, and so does the watchdog when a round takes over 10 seconds.

### `__attribute__((used, naked, noreturn)) static void start(void)`

The first instruction: interrupts off, the stack at its place whatever ran before.

- **needs**: nothing.

- **gives**: goes on in run().

- **touches**: the stack pointer.

- **fails**: never.

## screen.c

### `static void box(int x, int y, int w, int h, uint32_t color)`

Fills a box.

- **needs**: 0 <= x, y, w, h; x + w <= W, y + h <= HGT.

- **gives**: every point in it has the color.

- **touches**: the frame.

- **fails**: never.

### `static void write(int t)`

Writes one of the lines at its place.

- **needs**: 0 <= t < TEXTS; every letter of the line in its table and within the screen (picture.py sees to both).

- **gives**: the line drawn on PAPER.

- **touches**: the frame.

- **fails**: a letter that is not in the table is left out.

### `void screen_start(void)`

The whole screen anew, saying "ready".

- **needs**: the SDRAM (the chip's ROM has set it up).

- **gives**: all fixed lines and T_ready drawn; no bar.

- **touches**: the frame.

- **fails**: never.

### `void screen_say(int text, int percent)`

What goes on now.

- **needs**: screen_start(); text one of T_ready, T_busy, T_done, T_again; percent 0..100, or -1 for no bar.

- **gives**: the line and the bar show it. Nothing is drawn when nothing changed, so it may be called for every block.

- **touches**: the frame, rows 114 to 161.

- **fails**: a percent above 100 counts as 100.

### `void screen_why(uint32_t why)`

Why the updater runs, one line under the title.

- **needs**: screen_start().

- **gives**: the line for W_empty, W_damaged and W_tries; for all else nothing: who held the keys or asked for it knows.

- **touches**: the frame, rows 86 to 113.

- **fails**: an unknown reason writes nothing.

## start.c

### `FIRST __attribute__((used, noreturn)) static void broken(void)`

Any fault in the start itself, and any interrupt although none is on.

- **needs**: nothing.

- **gives**: does not return: a restart. The words that outlast a restart stay as they are, so a firmware that causes this three times is given up.

- **touches**: the reset register.

- **fails**: never.

### `FIRST __attribute__((used, noreturn)) static void lift(void)`

Carries the start from the flash into the OCRAM and goes on there.

- **needs**: to be the first C code; runs in the flash and calls nothing.

- **gives**: does not return: go() runs in the OCRAM, its own memory cleared, instructions fetched anew.

- **touches**: the OCRAM from 0x20240000 on; interrupts' and SysTick's switches; both caches, if the ROM left them on.

- **fails**: never.

### `FIRST __attribute__((used, naked, noreturn)) static void first(void)`

The first instruction of all.

- **needs**: nothing.

- **gives**: goes on in lift(); in the rescue program, which is where it belongs already, in go().

- **touches**: the stack pointer; interrupts off.

- **fails**: never.

### `static void settle(void)`

The caches written back and empty.

- **needs**: nothing.

- **gives**: what was written is in the memories; what is read or run next comes from there.

- **touches**: both caches; whether they are on stays.

- **fails**: never.

### `static void regions(void)`

The memories: 480 KB for code, 32 KB for work, nine regions, both caches on; exactly as the original start leaves them.

- **needs**: calm() before it (the caches off and empty); to run from the OCRAM: code and work memory change places.

- **gives**: the regions below; the SDRAM is written through.

- **touches**: GPR16, GPR17, the memory protection, the caches. What stood in code and work memory is lost.

- **fails**: never.

### `static void handed(void)`

Waits until dividers and switches of the clocks have handed over.

- **needs**: nothing.

- **gives**: no handover is under way.

- **touches**: nothing.

- **fails**: goes on after about a millisecond.

### `static void quick(void)`

The core to 600 MHz, its bus to 150.

- **needs**: the ROM's clocks; nobody uses the SDRAM.

- **gives**: ARM PLL 1200 MHz by 2; the core's voltage 1.275 V before that; every part of the chip has its clock; timers from the crystal. The SDRAM runs at 198 MHz then instead of 163.9 and gets the waits for that first: 9 cycles from opening a row to closing it, 12 for a refresh, as its data sheet asks.

- **touches**: CCM, PLL_ARM, DCDC, two registers of SEMC.

- **fails**: a PLL or a voltage that does not report within about 10 ms is used as it is.

### `static void wires(void)`

The five pins of the shift registers behind the keys.

- **needs**: the clocks of GPIO and IOMUXC: quick().

- **gives**: GPIO1.0 .1, GPIO3.4 .5 outputs, low; GPIO1.2 input.

- **touches**: their settings, GPIO1, GPIO3.

- **fails**: never.

### `static uint32_t guard(void)`

The flash chip guards the boot loader's 128 KB: until the power goes, it carries out no order to clear or write there, whoever gives it.

- **needs**: to run from the OCRAM: the flash is spoken to directly.

- **gives**: the status registers 1, 2, 3 as they stand afterwards, a byte each. TB and BP0 set, volatile (order 50 before 01): nothing in the chip is worn or lasts.

- **touches**: three free places of the controller's table, put back as they were; the chip's volatile guard bits.

- **fails**: bit 31 set: the chip did not answer, or did not take the bits, or has a kind of protection set that we do not know. The pedal starts all the same.

### `static void wide(int on)`

The processor's window onto the flash reads on four lines instead of one: four times as fast.

- **needs**: guard() has found QE set (without it the chip has no four lines); to run from the OCRAM; the caches on.

- **gives**: the window reads with order 6b on four lines, if that gives the same 1 KB as before; otherwise as the ROM has set it. Call with on = 0 to put the ROM's order back.

- **touches**: the place of the controller's table by which the window reads; the pins of the lines 2 and 3; the caches.

- **fails**: stays slow.

### `static uint32_t crc_fast(uint32_t crc, const uint8_t *p, uint32_t n)`

CRC-32, four bytes at a time.

- **needs**: n bytes at p. The first call fills the tables.

- **gives**: the same as crc_of(), about five times as fast.

- **touches**: crc_t.

- **fails**: never.

### `static void carry(uint32_t from, uint32_t to, uint32_t n)`

Copies a piece of a program out of the flash.

- **needs**: n bytes at `from` in the flash, room at `to`, which is a multiple of 4.

- **gives**: they stand at `to`.

- **touches**: those bytes, and up to 3 behind them.

- **fails**: never.

### `static int fetch(uint32_t at, uint32_t room, uint32_t *want, uint32_t *got)`

Is there a program at this place of the flash, and is it whole? If so it is in its memory afterwards, ready to run.

- **needs**: regions(); at: IMAGE, SLOT_A or SLOT_B; room: how much of the flash belongs to it (the first copy may go to the end of our 128 KB: the original updater is that long).

- **gives**: 0 when there is none (no mark, or a head that makes no sense), 1 when it is there and carries no check sum of ours: vectors 8 to 10 are 0 (the original's; ours before 0.9.1), 2 when its CRC-32 fits what now stands in the memories, -1 when it does not, or when the seal itself is damaged. want and got are the two sums.

- **touches**: code memory and SDRAM, where the program belongs; the caches; want, got, can_.

- **fails**: see the values. A place that cannot be read ends in broken().

### `__attribute__((noreturn)) static void leap(void)`

Runs the program that fetch() has put into memory.

- **needs**: fetch() gave 1 or 2.

- **gives**: does not return.

- **touches**: FALLS: the start has come to its end; the caches are written back; vectors at 0; the stack is the program's.

- **fails**: never by itself.

### `__attribute__((used, noreturn)) void go(void)`

The start.

- **needs**: lift().

- **gives**: does not return: the firmware runs; or the updater, with a NOTE that says why: the three keys are down on three looks, 5 ms apart          W_keys the word STAY at 0x400a4000 (our editor, the original's too)     W_asked no firmware, or an update that did not come to its end      W_empty the firmware's check sum does not fit                       W_damaged a firmware that tells when it is up did not, three times    W_tries When the start itself came to no end three times (a fault, or the watchdog bit), the fourth goes to rom() at once: whatever is wrong in the rest of it cannot shut the user out.

- **touches**: all of the above; TRIES; FALLS; NOTE. The watchdog stays on for our updater and for a firmware that says it can turn it off; for all others, the original updater too, it is off again. With FORWARD (only out of the RAM, from the editor's page) the word and the count are put back first: the user has asked for the firmware just now. The rescue program knows only one way: the updater beside it in the RAM; its NOTE has no reason and in place of the sums the cycles 64 KB of flash took on one line and on four.

- **fails**: the first copy of the updater damaged: the second; neither right: one without a sum, as the original's; none: rom().

## update.c

### `static uint32_t number(const uint8_t *m, int n)`

A number out of half bytes, highest first.

- **needs**: n <= 8 bytes at m.

- **gives**: the number; high halves of the bytes do not count.

- **touches**: nothing.

- **fails**: never.

### `static uint8_t *digits(uint8_t *to, uint32_t v, int n)`

A number into half bytes, highest first.

- **needs**: room for n <= 8 bytes at `to`.

- **gives**: the place behind them.

- **touches**: `to`.

- **fails**: never.

### `static void say(int yes)`

Answers yes or no, as the original updater does: f0 7e 48 03 7f|7e f7.

- **needs**: nothing.

- **gives**: the answer is on its way.

- **touches**: USB.

- **fails**: dropped when nobody listens.

### `static void text(uint8_t *to, const char *s, int n)`

A text field, filled up with zeros.

- **needs**: room for n bytes at `to`.

- **gives**: at most n - 1 letters of s, all below 80, then zeros.

- **touches**: `to`.

- **fails**: letters from 80 on become '?'.

### `void update_start(void)`

Nothing begun, nothing whole.

- **needs**: nothing.

- **gives**: the state after switching on.

- **touches**: up.

- **fails**: never.

### `int update_busy(void)`

Is an installation under way?

- **needs**: nothing.

- **gives**: 1 from the first 02 or 22 that was accepted.

- **touches**: nothing.

- **fails**: never.

### `void update_note(void)`

What the start has left for us: why the updater runs. It goes onto the screen.

- **needs**: screen_start().

- **gives**: note_ holds it; all zeros when there is none (behind the original start), or when its sum does not fit.

- **touches**: note_, the screen; NOTE is marked as read.

- **fails**: never.

### `static int begin(const uint8_t *m, int n)`

02: a part begins.

- **needs**: m: a whole message of n bytes.

- **gives**: yes, when 0b has allowed it, the part exists and size and blocks fit each other and the part. The start mark goes first: from the first 02 until the end the updater is what starts, whatever happens.

- **touches**: up; the first sector of the program when it is marked.

- **fails**: no; nothing of the flash was touched, or the mark's sector could not be cleared.

### `static int block(const uint8_t *m, int n)`

04: a block of a part.

- **needs**: m: a whole message of n bytes.

- **gives**: yes, when the block is in the flash, read back. The last block of a part may be filled up to 180 bytes, as the original program does it: only what the part still lacks is written. Yes also when it is the last one once more (its answer was lost): it is not written twice.

- **touches**: up; the block's place in the part, and the sectors it is the first to enter.

- **fails**: no: wrong sum, wrong number, too long, too short, not begun, behind the announced end, or the flash refuses. Then the same block may be sent again.

### `static int part_done(void)`

05: is the part whole?

- **needs**: nothing.

- **gives**: yes, when exactly the announced bytes and blocks are written.

- **touches**: up.whole.

- **fails**: no.

### `static void finish(void)`

09: the end of an update: mark the program and restart into it.

- **needs**: the program's part (00) whole in this session. Checked.

- **gives**: does not return when the mark is set.

- **touches**: the start mark; the screen.

- **fails**: returns with "Not complete" on the screen; no answer, as there never was one to 09.

### `static void version(const uint8_t *m, int n)`

0b: which version the computer brings.

- **needs**: m: a whole message of n bytes.

- **gives**: the next 02 is allowed, for every version: ours takes any image that fits. The original's refused those before V1.5.2; the page asks the user instead.

- **touches**: up.may.

- **fails**: a message without the flag 1 changes nothing.

### `static void hello(void)`

01: who is there.

- **needs**: nothing.

- **gives**: name, version and size of a block, laid out as the original's.

- **touches**: USB.

- **fails**: dropped when nobody listens.

### `static void chip_number(void)`

07: the flash chip's number, in the original order (each four bytes turned round).

- **needs**: nothing.

- **gives**: 16 half bytes.

- **touches**: USB.

- **fails**: zeros when the chip does not say.

### `static void installed(const uint8_t *m, int n)`

0a: which firmware is in the flash.

- **needs**: m: a whole message of n bytes.

- **gives**: "V1.8.2" out of the four letters at 0x20008, when asked with 01; an empty text otherwise.

- **touches**: USB.

- **fails**: an empty text when the flash cannot be read.

### `static void able(void)`

20: what we can do beyond the original's.

- **needs**: nothing.

- **gives**: f0 7e 48 20, our protocol 02 (01: without 25), sectors of 4096 bytes as a power of two (0c), the version's text (16), f7.

- **touches**: USB.

- **fails**: dropped when nobody listens.

### `static void sums(const uint8_t *m, int n)`

21: check sums of sectors, so that the computer sends only those that differ. f0 7e 48 21, place (8), how many (2, at most 16), f7.

- **needs**: m: a whole message of n bytes.

- **gives**: the same head, then a CRC-32 (8) for each sector.

- **touches**: USB.

- **fails**: an answer without sums: a place outside the firmware's parts, or the flash cannot be read.

### `static int sector(const uint8_t *m, int n)`

22: a whole sector. f0 7e 48 22, place (8), CRC-32 of the 4096 bytes (8), the bytes: seven at a time, first their high bits (that of the first byte lowest), f7.

- **needs**: m: a whole message of n bytes.

- **gives**: yes, when the sector holds exactly these bytes, read back. At the program's first sector the mark is left open. Sending it again does no harm.

- **touches**: that sector; before it the start mark, as in 02.

- **fails**: no: wrong length, wrong sum, a place outside the parts, or the flash refuses.

### `static void whole(const uint8_t *m, int n)`

23: the end of a fast update. f0 7e 48 23, then for the parts 00 01 02 10 in turn length (8) and CRC-32 (8), f7. The first four bytes of the program count as ff.

- **needs**: m: a whole message of n bytes.

- **gives**: when all four parts in the flash have these sums and the program is marked: yes, then a restart into it.

- **touches**: the start mark.

- **fails**: no, "Not complete" on the screen; the mark stays open, so the updater starts next time.

### `static void far(const uint8_t *m, int n)`

24: how far the computer is, for the bar: percent in two half bytes. f0 7e 48 24 hh ll f7.

- **needs**: m: a whole message of n bytes.

- **gives**: the bar shows it. No answer.

- **touches**: the screen.

- **fails**: a message of another length changes nothing.

### `static uint32_t ram(void)`

Writes the whole SDRAM but the screen's megabyte and reads it back, twice, with opposite bits.

- **needs**: nothing in the SDRAM that is still wanted; memory(): it is not cached.

- **gives**: 0 when every word came back; else how many did not, at most 255.

- **touches**: 0x80000000 to 0x81f00000; keeps the watchdog quiet.

- **fails**: see the value.

### `static void health(const uint8_t *m, int n)`

25: how the pedal is. f0 7e 48 25 xx f7; xx 01: the SDRAM is tested too, which takes some seconds.

- **needs**: m: a whole message of n bytes.

- **gives**: the head, then in half bytes: why the updater runs (2), tries (2), the firmware's sum as it should be (8) and as the start found it (8), which copy of the updater runs (1: 0 unknown, 1 first, 2 second), the chip's guard bits (8), the start's version (4); then what stands in the flash now, each 0 none, 1 without a sum, 2 whole, f damaged: start (1), first copy (1), second copy (1), firmware (1); keys that are down (8, the lowest 24 bits); bad words of the SDRAM (2), f f if not tested, f7.

- **touches**: USB; with 01 the SDRAM.

- **fails**: dropped when nobody listens; a test under way during an installation is not done.

### `static void hand_over(const uint8_t *m, int n)`

26: hand over to the USB downloader in the chip's ROM. f0 7e 48 26 52 4f 4d f7 ("ROM"), so that nothing does it by mistake.

- **needs**: m: a whole message of n bytes.

- **gives**: yes, then does not return: see rom(). Leaving it takes switching off and on, or a program that restarts.

- **touches**: see rom().

- **fails**: another text or an installation under way: no.

### `static void editor(const uint8_t *m, int n)`

The other family of messages, f0 21 25 7e "GP-2" 1x and a length: what the original program and ours ask a running pedal. An updater answers one: "are you the updater".

- **needs**: m: a whole message of n bytes.

- **gives**: to length 12 00 00 00 the answer 0, by which the original program knows an updater. Reading the record's fields is not offered: writing them never was needed by anybody we have seen (docs/BOOTLOADER.md).

- **touches**: USB.

- **fails**: everything else gets no answer.

### `void update_message(const uint8_t *m, int n)`

A message of the computer.

- **needs**: m: n bytes from f0 to f7, no byte between them above 7f (main.c sees to it).

- **gives**: it is carried out and answered.

- **touches**: what the message asks for, never anything outside the four parts of the firmware.

- **fails**: what we do not know, 08 (the pedal's own record) among it, gets no answer and does nothing.

## usb.c

### `static void go(int q, volatile void *data, uint32_t n)`

Hands a transfer to the controller.

- **needs**: q open; its last transfer over (else it is lost); n <= 512 bytes at `data`, in memory without a cache, untouched until it is done.

- **gives**: the transfer waits for the computer.

- **touches**: the descriptor and queue head of q, PRIME, us.busy.

- **fails**: when a new request comes in between, the controller does not take it; request() clears that up.

### `static void flush(uint32_t bits)`

Takes back what waits on some endpoints.

- **needs**: nothing.

- **gives**: nothing of theirs waits or is marked as done.

- **touches**: FLUSH, DONE, us.busy.

- **fails**: gives up after 100 tries; what is left is then an old transfer that still may come.

### `static void open_(int q, uint32_t most)`

Opens an endpoint.

- **needs**: nothing of it waits (flush()); most: 64 for control, 512 for MIDI.

- **gives**: it answers, counting its packets from the start.

- **touches**: its queue head, CTRL.

- **fails**: never.

### `static void fresh(void)`

As after a reset of the bus: no address, no configuration.

- **needs**: the controller running or about to.

- **gives**: only requests are answered.

- **touches**: all endpoints, ADDR, us.

- **fails**: never.

### `static int describe(uint32_t what)`

Answers a request with a description.

- **needs**: what: high byte its kind, low byte its number.

- **gives**: its length, copied to `answer`; -1 when there is none of that kind.

- **touches**: `answer`.

- **fails**: -1.

### `static void request(void)`

One request of the computer.

- **needs**: SETUP says that one has come.

- **gives**: it is answered or refused; after SET_CONFIGURATION 1 the MIDI endpoints are open and listening.

- **touches**: endpoints 0, 1, on a configuration 6, 7; ADDR; `answer`, us.

- **fails**: what we do not know is refused (stall); the next request lifts that.

### `void usb_start(void)`

Starts USB.

- **needs**: memory(), clocks(); the shared memory without a cache.

- **gives**: the computer sees a new device; from now on usb_turn() has to come round at least every 50 ms, but for the flash's work.

- **touches**: the first USB controller and its transceiver, PLL 3's branch for it, `QH`, `TD`, us.

- **fails**: a controller that does not leave its reset in about 10 ms is set up all the same.

### `void usb_turn(void)`

One round: resets, requests, transfers that are done.

- **needs**: usb_start().

- **gives**: all that has come up to now is dealt with; a packet of MIDI waits for usb_get().

- **touches**: USB, us.

- **fails**: an empty packet or one with an error is thrown away and the next awaited.

### `int usb_get(uint8_t *to, int room)`

The next bytes of MIDI, taken out of USB's groups of four.

- **needs**: usb_start(); room >= 3.

- **gives**: how many were put at `to`, up to room; 0 when nothing waits. Order and content as sent; messages may be cut anywhere.

- **touches**: `to`, us; asks for the next packet when this one is used up.

- **fails**: groups that carry no MIDI are left out.

### `int usb_send(const uint8_t *m, int n)`

Sends one whole message to the computer.

- **needs**: m begins with f0 and ends with f7; n <= 384 (one packet).

- **gives**: n when it was taken by the controller.

- **touches**: `out_`, endpoint 7.

- **fails**: 0 when no computer has set us up, or the last message was not fetched for about 200 ms: this one is dropped, and the computer asks again.
