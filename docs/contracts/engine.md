# Contracts: engine

**needs**: the caller's duty. **gives**: what holds afterwards, and the value. **touches**: all it changes. **fails**: what it does when something goes wrong. The lines below them come from the source by themselves.

## engine/actions.c

### show

`static void show(int id)`  (line 8)

- **needs**: main loop
- **gives**: screen id is on show
- **touches**: the screen
- **fails**: nothing when it is there already
- calls: screen_go
- called by: act, act_event, bank, control, switched

### switched

`static void switched(int id, int v)`  (line 9)

- **needs**: v from a control change
- **gives**: screen id opens from 64 on, closes below
- **touches**: the screen
- **fails**: nothing when it is so already
- calls: screen_go, show
- called by: control

### bank

`static void bank(uint8_t *ctx, int how)`  (line 10)

- **needs**: ctx: the memory all screens share; how 0 up, 1 down, 2 look
- **gives**: the patch four further, or the bank screen
- **touches**: patch or screen, ctx[0xd]
- **fails**: never
- calls: bank_direct, patch_now, patch_select, show
- called by: act

### act

`static void act(uint8_t *ctx, int f)`  (line 11)

- **needs**: f a footswitch function's number
- **gives**: it is done: CTRL, screens, drums, tap, banks, patches, scenes, page, loop
- **touches**: what the function touches
- **fails**: an unknown number does nothing
- calls: bank, ctrl_press, drum_index, drum_index_set, drum_on, drum_on_set, exp1_page, exp1_page_set, loop_switch, patch_now, patch_select, scene_set, scene_step, show, tap
- called by: control, feet

### pair

`static int pair(int a, int b)`  (line 21)

- **needs**: places a and b, -1 for none
- **gives**: 1 when one of them has a function
- **touches**: nothing
- **fails**: never
- calls: foot_function
- called by: feet

### feet

`static void feet(uint8_t *ctx, int k, int how)`  (line 22)

- **needs**: k the switch, how PRESS, CLICK, HOLD or REPEAT
- **gives**: its function is done: at the press when nothing else could be meant, else when the foot leaves; hold does the second one, patches and banks repeat
- **touches**: see act()
- **fails**: switches without a function, or a jack that is no switch, do nothing
- calls: act, exp2_foot_function, foot_function, jack_mode, pair
- called by: act_event, draw_home

### control

`static void control(uint8_t *ctx, int c, int v)`  (line 30)

- **needs**: c, v 0 to 127 (tempo more) from MIDI
- **gives**: what the manual says for that control change
- **touches**: see the functions it calls
- **fails**: numbers without a meaning do nothing
- calls: act, ctrl_press, drum_index_set, drum_on_set, drum_vol_set, exp1_page, exp1_page_set, exp_page_apply, knob_part, knob_turn, lim, loop_arm, loop_armed, loop_auto_set, loop_back_set, loop_do, loop_half_set, loop_place_set, loop_play_vol, loop_rec_vol, loop_state, patch_now, patch_select, quick_knob, quick_slot, scene_set, scene_step, show, slot_set, switched, tap, tempo_get, tempo_set, vol_get, vol_set
- called by: act_event

### act_event

`int act_event(uint8_t *ctx, const ev_t *e)`  (line 45)

- **needs**: ctx as above, e an event no screen wanted
- **gives**: knobs, pedals, keys, footswitches and control changes do what they do everywhere; BACK and SAVE held together open the hardware check; 0
- **touches**: see the functions it calls
- **fails**: events of other kinds do nothing
- calls: chain_at, control, copy, drum_on, drum_on_set, exp_apply, feet, fx_now, jack_mode, master_set, patch_name, patch_now, patch_save, screen_go, show, slot_on, slot_set

### over_cut

`uint32_t over_cut(void)`  (line 55)

- **needs**: nothing
- **gives**: the blocks that were switched off because the effects took all the time, one bit each
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_over

### over_seen

`void over_seen(void)`  (line 55)

- **needs**: the warning was left
- **gives**: nothing is told any more
- **touches**: cut_
- **fails**: never
- calls: nothing of ours
- called by: over_exit

### act_run

`static int act_run(uint8_t *ctx)`  (line 56)

- **needs**: called several times a second on every screen
- **gives**: lamps show blocks, footswitches and page, each sent only when it changes; what relief() in frame.c has taken out of the sound is switched off properly and the warning opens; it opens too, with nothing switched off, when effects need over 90 percent for a second in all; 0
- **touches**: the lamps, the screen, the meter of the load, G.p.on, cut_
- **fails**: never
- calls: ctrl_lit, exp1_page, foot_function, led, loop_is_on, millis, patch_now, scene_now, screen_go, slot_none, slot_on, slot_set, tempo_get

### midi_out

`void midi_out(int port, const uint8_t *m, int n)`  (line 76)

- **needs**: n 1 to 3 bytes of one message; port 0 socket, 1 USB
- **gives**: sent
- **touches**: the outgoing buffers; interrupts off for a moment
- **fails**: dropped when the buffer is full or USB not up
- calls: v_din, v_lock, v_unlock, v_usb_out
- called by: clock_tick, health_step, midi_rest, midi_send, out

### midi_rest

`void midi_rest(int kind, int port, int ch, const uint8_t *m, int n)`  (line 79)

- **needs**: a message midi.c does not use itself; kind 3 control, 4 program change; ch 0 to 15
- **gives**: passed on to both outputs; and when source and channel fit: patches, banks (0) and the high part of the tempo (73) are taken, all others go to the screens as events
- **touches**: the outputs, the patch, its memory of bank and high part
- **fails**: what does not fit is only passed on
- calls: midi_ch, midi_out, midi_source, patch_select, ui_post
- called by: call_old

### midi_send

`void midi_send(int ch, int c, int v)`  (line 84)

- **needs**: ch 1 to 16, c 0 to 127 a control change, from 128 a program change
- **gives**: sent to each output whose channel fits
- **touches**: the outputs
- **fails**: nothing for ch 0 or less
- calls: midi_ch, midi_out
- called by: midi_event, msg_send

### act_register

`void act_register(void)`  (line 88)

- **needs**: once at start, before the first screen
- **gives**: act_event() hears every key, switch, knob, pedal and control change no screen wants; act_run() runs with every screen
- **touches**: the tables of ui.c
- **fails**: never; the table has room for 190, 170 are used
- calls: common_binds, common_run
- called by: panel_start

## engine/boot.c

### install

`int install(void)`  (line 9)

- **needs**: flash_start(); the library at flash 0x500000
- **gives**: 0; the library stands at 0x813ba000 with addresses in place of distances, LIB points to it
- **touches**: 0x813ba000 up to 2 MB, LIB, MODULE
- **fails**: -1 when its length or sum is wrong or it is too long: LIB stays 0 and no effect can be loaded; the rest of the pedal works
- calls: memcpy
- called by: data

### data

`static void data(void)`  (line 15)

- **needs**: clocks, pins, caches, timer; called once by boot()
- **gives**: backlight, flash, patches, settings, library and USB are up, the last patch is loaded; the flash chip guards the boot loader's place. Settings that are not ours or older than 1.8.2 start anew, the patches stay
- **touches**: G, the stores (writes them only when they were empty or old), the display's light, USB, the chip's guard
- **fails**: a store that cannot be read counts as empty and is begun anew
- calls: boot_guard, boot_why, defaults, flash_start, go, install, log_read, log_write, memset, patch_select, settings_apply, stores_open, v_pwm, v_usb_mode
- called by: boot

### boot

`__attribute__((noreturn)) void boot(void)`  (line 22)

- **needs**: called by begin_() with our memory loaded, interrupts on or off
- **gives**: does not return: the pedal runs
- **touches**: everything
- **fails**: a part that never answers may hold the start up; the updater's keys are the way out
- calls: audio_start, data, display_on, irq_clean, loop_init, main_step, panel_start, v_cache, v_clocks, v_pins, v_timer, v_uart, v_wait
- called by: begin_

### main_step

`void main_step(void)`  (line 27)

- **needs**: boot() has set all up; called for ever
- **gives**: one round: screen, effects to load, settings to write, editor, MIDI socket; after 5 seconds the start is told that we are up
- **touches**: what those touch
- **fails**: never; a round may take up to a flash sector's time (400 ms at most by the data sheet), the sound goes on in its interrupt
- calls: boot_up, e_midi, editor_poll, editor_push, engine_apply, looped, settings_poll, ui_poll, v_uart_in, v_uart_new
- called by: boot

## engine/bootarea.c

### crc32

`static uint32_t crc32(uint32_t crc, const uint8_t *p, uint32_t n)`  (line 19)

- **needs**: n bytes at p; crc 0 to begin, else the last result
- **gives**: the CRC-32 of all so far, as zip has it
- **touches**: its table, filled at the first call
- **fails**: never
- calls: nothing of ours
- called by: boot_go, boot_kind, boot_may, program_ok, record

### word

`static uint32_t word(const uint8_t *p)`  (line 20)

- **needs**: 4 bytes at p
- **gives**: them as a number, low byte first
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: boot_kind, boot_may, program_ok

### boot_guard

`int boot_guard(int on)`  (line 24)

- **needs**: flash_start(); the main loop, or interrupts off
- **gives**: on 1: the flash chip carries out no order to clear or write 0x0 to 0x1ffff until the power goes; 0: it does. 0 when that is so
- **touches**: the chip's volatile guard bits (order 50 before 01, nothing in the chip is worn), two places of the controller's table for a moment, guard_
- **fails**: -1 and bit 31 of guard_ when the chip does not answer, takes the bits not, or has a kind of protection we do not know; a second register changed by the order is put back at once
- calls: job, v_lock, v_unlock
- called by: boot_write, data

### boot_why

`static void boot_why(void)`  (line 38)

- **needs**: once at the start
- **gives**: why_ holds why the pedal started; the chip's list is empty for the next time
- **touches**: why_, the reset controller's status
- **fails**: never
- calls: nothing of ours
- called by: data

### boot_up

`static void boot_up(void)`  (line 40)

- **needs**: the main loop, every round
- **gives**: 5 seconds after the start, once: the start's counter of tries is 0 again
- **touches**: the word at 0x400f8028, only when our start has left its mark in it
- **fails**: never
- calls: millis
- called by: main_step

### program_ok

`static int program_ok(const uint8_t *b, uint32_t at, uint32_t room)`  (line 44)

- **needs**: b: the flash's content from at on, at least room bytes
- **gives**: what stands there, as the start judges it: 0 no program, 1 one without a sum, 2 whole, -1 damaged
- **touches**: nothing
- **fails**: nothing outside of room is read
- calls: crc32, word
- called by: boot_kind, boot_may, health_look

### boot_kind

`static int boot_kind(const uint8_t *b, uint32_t *version)`  (line 49)

- **needs**: 128 KB at b
- **gives**: K_OURS when the start's sum, the empty rest behind it and both updaters are right; K_FIRST for the one we know, byte for byte but the record; its version
- **touches**: *version
- **fails**: K_NONE for everything else
- calls: crc32, program_ok, word
- called by: boot_may, health_look

### window_fresh

`static void window_fresh(uint32_t at, uint32_t n)`  (line 56)

- **needs**: at a multiple of 32
- **gives**: the next read of that flash through the window comes from the chip
- **touches**: the data cache
- **fails**: never
- calls: nothing of ours
- called by: boot_may, health_look, record

### boot_may

`static int boot_may(uint32_t crc, int *kind)`  (line 60)

- **needs**: the main loop; STAGE filled by the editor
- **gives**: 0: STAGE holds the bytes announced, a boot loader we know, with the same first two sectors as the pedal has, and the firmware in the flash is whole; its kind. The second sector (0x1000) need not be the same while its first word in the flash is missing or half there: then the power went during an earlier writing, and this one mends it
- **touches**: *kind, the data cache
- **fails**: B_WRONG, B_UNKNOWN, B_FIRMWARE: the first that is not so; nothing is written in any case
- calls: boot_kind, crc32, program_ok, window_fresh, word
- called by: boot_go, boot_offer

### boot_sector

`static int boot_sector(uint32_t at)`  (line 66)

- **needs**: not in an image built with --no-boot; the guard down, boot_free 1, interrupts off; at a multiple of 4096
- **gives**: 1: the sector holds what STAGE holds, read back
- **touches**: that sector, unless it is right already
- **fails**: 0 after five tries
- calls: flash_erase, flash_is, flash_write
- called by: boot_write

### boot_entry

`static int boot_entry(void)`  (line 68)

- **needs**: not in an image built with --no-boot; the guard down, boot_free 1, interrupts off
- **gives**: 1: the sector at 0x1000 holds what STAGE holds, its first word written after all the rest had been read back
- **touches**: flash 0x1000 to 0x1fff
- **fails**: 0 after five tries; without the first word the ROM takes nothing there for true
- calls: flash_erase, flash_is, flash_write
- called by: boot_write

### boot_write

`static int boot_write(int kind)`  (line 70)

- **needs**: not in an image built with --no-boot; boot_may() gave 0 and the user held SAVE; the sound is off
- **gives**: the boot loader is the staged one, but its record's place and the first sector, which are not touched. Order: updater; then 0x1000 cleared, the start, 0x1000 back
- **touches**: flash 0x6000 to 0x1ffff and 0x1000 to 0x3fff, only what differs; the guard goes down and up again
- **fails**: B_FAILED: the old start stands; B_LOST: the start is not whole, call again before the power goes; without power the chip's ROM waits on USB
- calls: boot_entry, boot_guard, boot_sector, flash_erase, flash_is, v_lock, v_unlock
- called by: boot_go

### looped

`static int looped(const uint8_t *b, int n)`  (line 86)

- **needs**: bytes from the MIDI socket
- **gives**: 1 while the hardware check runs: they are for it; our own message among them is counted
- **touches**: cable_back
- **fails**: 0 at all other times
- calls: nothing of ours
- called by: main_step

### health_midi

`void health_midi(int on)`  (line 87)

- **needs**: the hardware check
- **gives**: on 1: MIDI in is only looked at for our own message, counted anew; 0: as always
- **touches**: cable_on, cable_sent, cable_back, cable_at
- **fails**: never
- calls: millis
- called by: check_create, check_exit

### health_look

`void health_look(health_t *h)`  (line 88)

- **needs**: the main loop; takes about a tenth of a second
- **gives**: whose boot loader, whether the firmware is whole, the guard, why the pedal started, which boot loader waits
- **touches**: h, the data cache
- **fails**: what cannot be read counts as damaged
- calls: boot_kind, program_ok, window_fresh
- called by: boot_create, check_create, record

### health_step

`void health_step(health_t *h)`  (line 92)

- **needs**: the hardware check, every picture
- **gives**: every 0.3 s a MIDI message goes out; how many went and came; the guitar's highest level since the last call, falling a dB a picture
- **touches**: h, e_in_top, the MIDI output
- **fails**: never
- calls: midi_out, millis
- called by: check_run

### boot_go

`int boot_go(void)`  (line 97)

- **needs**: the user has held SAVE on the boot loader's screen
- **gives**: the answer of boot_write(); before it, the staged one is looked at once more, all of it, as when it was offered
- **touches**: see there; whether the old start was lost is remembered
- **fails**: B_LOCKED in an image built with --no-boot; B_WRONG when nothing waits or what waits has changed; else see boot_may(); B_LOST again when the old start is gone and what waits has changed
- calls: boot_may, boot_write, crc32
- called by: boot_run

### restart_now

`__attribute__((noreturn)) void restart_now(void)`  (line 105)

- **needs**: nothing
- **gives**: does not return: the pedal starts anew, into the firmware if there is one
- **touches**: the word at 0x400a4000, the reset register
- **fails**: never
- calls: nothing of ours
- called by: boot_run

### boot_offer

`static int boot_offer(uint32_t crc)`  (line 107)

- **needs**: the main loop; crc: the sum the computer has of what it staged
- **gives**: 0: the pedal shows the question to its user; nothing is written before the answer
- **touches**: boot_waits, boot_crc, the screen
- **fails**: why not, see boot_may(); B_LOCKED for a good one in an image that may not write
- calls: boot_may, screen_go
- called by: record

## engine/chip.c

### put

`static void put(uint32_t a, uint32_t clear, uint32_t set)`  (line 9)

- **needs**: a register of the FlexSPI controller
- **gives**: clear bits are 0, set bits are 1
- **touches**: that register
- **fails**: never
- calls: nothing of ours
- called by: audio_start, begin, bus_byte, channel, e_loop, flash_start, fx_fault, fx_give, fx_take, irq_uart, pll, seam, store, usb_answer and 16 more

### fx_quiet

`static void fx_quiet(void)`  (line 12)

- **needs**: flash_start()
- **gives**: no command is under way on the bus
- **touches**: nothing
- **fails**: stands still if the controller never comes to rest
- calls: nothing of ours
- called by: flash_start, v_flexspi

### fx_fault

`static int fx_fault(uint32_t s)`  (line 27)

- **needs**: s: what INTR said
- **gives**: 0 when s holds no error; else the error is taken down, both queues are empty and the result says which: 7001 took too long, 7002 not valid, 7003 no turn
- **touches**: INTR, both queues
- **fails**: never
- calls: put
- called by: fx_give, fx_take, v_flexspi

### fx_take

`static int fx_take(uint8_t *to, uint32_t n)`  (line 30)

- **needs**: a reading command was started for n bytes; n bytes at to
- **gives**: 0 and exactly n bytes at to
- **touches**: to, the receiving queue
- **fails**: the number of fx_fault(); to then holds only what came before. Waits without limit for a chip that is silent and reports nothing
- calls: fx_fault, put
- called by: v_flexspi

### fx_give

`static int fx_give(const uint8_t *from, uint32_t n)`  (line 39)

- **needs**: a writing command was started for n bytes; n bytes at from
- **gives**: 0 when all n bytes are handed over
- **touches**: the sending queue
- **fails**: the number of fx_fault()
- calls: fx_fault, put
- called by: v_flexspi

### v_flexspi

`int v_flexspi(uint32_t base, const void *what)`  (line 47)

- **needs**: flash_start(); what: port, kind (0 no data, 2 reads, 3 writes), place of the command, address, data, bytes up to 256 for a write. Not from an interrupt, and not while code runs from the flash
- **gives**: 0 when the command is done and the bus at rest. A write only starts the chip's work: store.c asks for its status afterwards
- **touches**: the flash chip as the command says, FlexSPI
- **fails**: a number from 7001 to 7003
- calls: fx_fault, fx_give, fx_quiet, fx_take, put
- called by: job

### flash_start

`int flash_start(void *dev, int x)`  (line 55)

- **needs**: runs from memory other than the flash; dev: room for the description
- **gives**: the controller is set for the W25Q64 with our table of commands; dev describes it; 0. In a diagnostics image the table holds only reading commands
- **touches**: FlexSPI, dev
- **fails**: stands still if the controller never leaves its reset
- calls: fx_quiet, put
- called by: data

## engine/drums.c

### rd

`static int rd(void)`  (line 11)

- **needs**: nothing
- **gives**: 0 to 65535, by chance enough for drums
- **touches**: rnd
- **fails**: never
- calls: nothing of ours
- called by: drums_block, hit

### hit

`static void hit(int v, int loud, int wait, int exact)`  (line 13)

- **needs**: the audio interrupt; v a voice letter's number, loud 0 to 3, wait in samples, exact: no human variation
- **gives**: that sound starts then, in a strength near the one asked for, never the same recording twice in a row if there are several; hi-hats silence each other, at most two of a kind ring
- **touches**: one voice of V, turn
- **fails**: nothing when the sounds are not ours or have no such letter; with all 14 voices busy the one nearest its end gives way
- calls: rd
- called by: drums_block

### sat16

`static inline int sat16(int y)`  (line 26)

- **needs**: y a whole number
- **gives**: y held within 16 bits
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: unpack

### sat16#2

`static inline int sat16(int y)`  (line 28)

- **needs**: y a whole number; the pedal's version, one instruction
- **gives**: y held within 16 bits
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: unpack

### unpack

`static void unpack(voice_t *v)`  (line 30)

- **needs**: v a voice with sound left
- **gives**: its next 32 samples stand in b
- **touches**: v, 33 bytes further on
- **fails**: never; b is right only from the start of a sound on
- calls: sat16
- called by: drums_block

### drums_beat

`double drums_beat(void)`  (line 36)

- **needs**: nothing
- **gives**: quarter notes since the bar began, -1 when no drums play
- **touches**: nothing
- **fails**: -1
- calls: nothing of ours
- called by: begin, clock_phase, commands, e_loop

### drums_nudge

`void drums_nudge(double beats)`  (line 37)

- **needs**: the audio interrupt
- **gives**: the drums stand that much further on; a jump leaves out the hits it passes, a small step does not repeat any
- **touches**: pos, next
- **fails**: nothing when no drums play
- calls: nothing of ours
- called by: clock_phase, e_loop

### drums_block

`void drums_block(float *mix)`  (line 40)

- **needs**: once a block; mix 64 frames in pairs
- **gives**: the drums are added to mix: hits on the sample, swing, a fill each eighth bar; started, stopped and changed as the control bytes say
- **touches**: mix, the drums' state
- **fails**: silence with sounds that are not ours
- calls: clock_fine, clock_phase, hit, midi_drums, rd, unpack
- called by: e_loop, record

### e_drums

`void e_drums(int32_t *out)`  (line 70)

- **needs**: out 64 numbers
- **gives**: silence: the drums are mixed elsewhere; kept for its old address
- **touches**: the 64 numbers at out
- **fails**: never
- calls: nothing of ours

## engine/drv.c

### put

`JOINED void put(uint32_t a, uint32_t clear, uint32_t set)`  (line 15)

- **needs**: a register of 32 bits that may be read and written, aligned to 4
- **gives**: the bits of clear are 0, those of set are 1 (set wins), the others as before
- **touches**: that register
- **fails**: never; not safe against an interrupt that changes the same register
- calls: nothing of ours
- called by: audio_start, begin, bus_byte, channel, e_loop, flash_start, fx_fault, fx_give, fx_take, irq_uart, pll, seam, store, usb_answer and 16 more

### set16

`static void set16(uint32_t a, uint32_t clear, uint32_t set)`  (line 16)

- **needs**: a register of 16 bits, aligned to 2
- **gives**: as put(), for 16 bits
- **touches**: that register
- **fails**: never; not safe against an interrupt that changes the same register
- calls: nothing of ours
- called by: begin_, v_enc_init, v_enc_load, v_light, v_pins, v_pwm

### v_lock

`__attribute__((naked, section( ))) uint32_t v_lock(void)`  (line 20)

- **needs**: nothing; may be nested when each result is given back in reverse order
- **gives**: interrupts are off; returns what PRIMASK was, for v_unlock()
- **touches**: PRIMASK, r0 only: callers from assembly rely on that
- **fails**: never
- calls: nothing of ours
- called by: boot_guard, boot_write, engine_apply, go, led, loop_arm, midi_out, record, scene_set, shut, speed_run, ui_post, v_clocks, v_din and 3 more

### v_unlock

`__attribute__((naked, section( ))) void v_unlock(uint32_t was)`  (line 21)

- **needs**: was: what v_lock() returned
- **gives**: interrupts as they were before that v_lock()
- **touches**: PRIMASK
- **fails**: never
- calls: nothing of ours
- called by: begin_, boot_guard, boot_write, engine_apply, go, led, loop_arm, midi_out, open_, record, scene_set, speed_run, ui_post, v_clocks and 4 more

### irq_on

`static void irq_on(int n, int level)`  (line 22)

- **needs**: n: number of the chip's interrupt (0 to 159), level 0 (first) to 15 (last); its cause set up already
- **gives**: the interrupt is let through with that priority
- **touches**: its priority byte and its enable bit in the NVIC
- **fails**: never
- calls: nothing of ours
- called by: audio_start, v_gpt_go, v_lcd_init, v_pit_init, v_uart, v_usb_mode

### irq_clean

`void irq_clean(void)`  (line 24)

- **needs**: called with interrupts off, before any of ours is turned on
- **gives**: no interrupt of the chip is enabled or waiting, SysTick is off and not waiting: whatever the updater left behind is gone
- **touches**: SysTick control, ICSR, all ICER and ICPR
- **fails**: never
- calls: nothing of ours
- called by: begin_, boot

### irq_none

`void irq_none(void)`  (line 25)

- **needs**: entered by an interrupt or fault that has no handler of its own
- **gives**: an interrupt nobody asked for is turned off and the program goes on
- **touches**: the enable bit of that interrupt
- **fails**: a fault (number below 16) stands still for ever, so that a debugger finds it; the updater's keys at power-on are the way out
- calls: nothing of ours
- runs in an interrupt

### irq_tick

`void irq_tick(void)`  (line 26)

- **needs**: entered by SysTick when its 24 bit counter goes round, every 28 ms
- **gives**: TURNS is one more
- **touches**: TURNS (0x2025e39c)
- **fails**: never; TURNS itself overflows after 3.8 years
- calls: nothing of ours
- runs in an interrupt

### v_timer

`void v_timer(void)`  (line 27)

- **needs**: v_clocks(): the core at 600 MHz
- **gives**: SysTick counts down through 24 bits at 600 MHz with its interrupt on; time starts at 0
- **touches**: SysTick, TURNS
- **fails**: never
- calls: nothing of ours
- called by: boot

### millis

`uint32_t millis(void)`  (line 28)

- **needs**: v_timer(); callable from an interrupt
- **gives**: milliseconds since v_timer(), also when the counter has gone round but its interrupt could not count yet
- **touches**: nothing
- **fails**: never; the result goes round after 49.7 days, so compare differences only
- calls: nothing of ours
- called by: act_run, boot_up, capture_name, check_create, check_run, cpu_max_step, health_midi, health_step, meter_step, panel_start, settings_poll, start_create, start_run, strobe_step and 5 more

### cycles

`static void cycles(uint32_t n)`  (line 31)

- **needs**: v_timer(); n below 16 million
- **gives**: returns after at least n cycles of the core
- **touches**: nothing
- **fails**: never; without SysTick running it would not return
- calls: nothing of ours
- called by: clock_fine, clock_phase, sit, tick, v_wait

### v_wait

`void v_wait(int ms)`  (line 32)

- **needs**: v_timer()
- **gives**: returns after ms milliseconds, at once for 0 or less; interrupts go on meanwhile
- **touches**: nothing
- **fails**: never
- calls: cycles
- called by: boot, to_updater, v_usb_mode

### ways

`JOINED void ways(uint32_t op)`  (line 35)

- **needs**: op: the cache register that works on one set and way at a time (clean, invalidate or both); interrupts may go on
- **gives**: the operation is done for every line of the data cache
- **touches**: CSSELR (data cache chosen), the cache as op says
- **fails**: never
- calls: nothing of ours
- called by: begin_, v_cache

### v_cache

`INSIDE void v_cache(void)`  (line 36)

- **needs**: interrupts off; runs from the code memory. What the data cache holds must be worth keeping: it is written back first (reset.c empties a cache that was off)
- **gives**: nine memory regions set: SDRAM and OCRAM cached with write back, the first 16 KB of OCRAM and the frame buffers not or written through, everything not named closed; both caches on and empty
- **touches**: MPU, CCR, SHCSR (memory faults on), both caches
- **fails**: an access outside the regions becomes a memory fault from here on
- calls: put, ways
- called by: begin_, boot

### settled

`JOINED void settled(void)`  (line 46)

- **needs**: nothing
- **gives**: the clock dividers and switches have taken their new values
- **touches**: nothing
- **fails**: never by itself; stands still if the chip never confirms, which has not been seen
- calls: nothing of ours
- called by: v_clocks

### pll

`JOINED void pll(uint32_t a, uint32_t clear, uint32_t set)`  (line 47)

- **needs**: a: one of the PLL registers, its bypass on already
- **gives**: the PLL runs with the bits given, has locked, and the bypass is off
- **touches**: that register
- **fails**: stands still if the PLL never locks
- calls: put
- called by: v_clocks

### pfd

`JOINED void pfd(uint32_t a, int n, uint32_t v)`  (line 48)

- **needs**: a: PFD register of the 480 or 528 MHz PLL, n 0 to 3, v 12 to 35
- **gives**: branch n runs at PLL * 18 / v; it is gated while it changes
- **touches**: byte n of that register; what this branch feeds stops for a moment
- **fails**: never. Must not run from memory that this branch clocks: PFD 2 of the 528 MHz PLL is the SDRAM's
- calls: nothing of ours
- called by: v_clocks

### v_clocks

`INSIDE void v_clocks(void)`  (line 49)

- **needs**: runs from the code memory, called once at start
- **gives**: core 600 MHz at 1.275 V, bus 150 MHz, SDRAM 198 MHz with waits that fit its data sheet, sound clock 786.48 MHz, display clock, serial ports 80 MHz, timers and flash clocks, every part of the chip clocked
- **touches**: CCM, PLLs, DCDC voltage, SEMC timing registers 1 and 2; interrupts are off meanwhile
- **fails**: gives up waiting for the voltage after 100000 looks and goes on; pll() and settled() may stand still
- calls: pfd, pll, put, settled, v_lock, v_unlock
- called by: boot

### v_pins

`void v_pins(void)`  (line 67)

- **needs**: v_clocks()
- **gives**: every pin has its job, pulls and strength; all outputs of the three ports start low; crossbar joins knobs, timer and analog converter; pins 8 and 9 of port 1 report both edges
- **touches**: IOMUXC, GPIO1 to 3, crossbar 1, GPR6
- **fails**: never. The display's reset pin is low afterwards: boot() lifts it
- calls: put, set16
- called by: boot

### v_out

`void v_out(int bit, int on)`  (line 84)

- **needs**: bit: output 0 to 47
- **gives**: the output has its new state in BOX; the pedal shows it with the next v_shift()
- **touches**: BOX bytes 6 to 11
- **fails**: a bit outside 0 to 47 changes nothing. Not safe against an interrupt that calls it too: panel.c is the only one that does so from there
- calls: nothing of ours
- called by: display_on, lit_, v_input

### v_shift

`void v_shift(void)`  (line 85)

- **needs**: v_pins()
- **gives**: all 48 outputs change together to what BOX holds; the keys as they are now stand in BOX bytes 0 to 5, a 0 bit is a key held down; four keys with pins of their own are put into byte 3
- **touches**: GPIO1, GPIO3, BOX bytes 0 to 5
- **fails**: never; takes about as long as 48 clock pulses, and must not be interrupted by itself
- calls: put
- called by: display_on, panel_scan, v_input

### v_input

`int v_input(int type)`  (line 93)

- **needs**: type 0 to 3: guitar kind as Setup names it
- **gives**: the two switches ahead of the input converter stand for that kind; returns 0
- **touches**: outputs 41 and 42, v_shift()
- **fails**: never; what the switches do to the level is not measured yet
- calls: v_out, v_shift
- called by: engine_apply, settings_apply

### v_enc_init

`void v_enc_init(uint32_t base, const void *how)`  (line 96)

- **needs**: base: one of the four quadrature counters; how: not used, kept for the old address
- **gives**: the counter is reset to 0 and counts over 32 bits
- **touches**: that counter's registers
- **fails**: never
- calls: set16
- called by: panel_start

### v_enc_load

`void v_enc_load(uint32_t base)`  (line 97)

- **needs**: v_enc_init()
- **gives**: the counter starts from its initial value
- **touches**: its control register
- **fails**: never
- calls: set16
- called by: panel_start

### v_enc_at

`uint32_t v_enc_at(uint32_t base)`  (line 98)

- **needs**: v_enc_init()
- **gives**: the count since the start, 32 bits, both halves from the same moment
- **touches**: the chip holds the lower half and starts a new difference
- **fails**: never
- calls: nothing of ours
- called by: panel_start, turned_by

### v_adc_init

`void v_adc_init(int n)`  (line 103)

- **needs**: v_clocks(), v_pins(); n: not used
- **gives**: the converter has measured its own error, eleven inputs are measured in turn by hardware, and all smoothed values start at 0
- **touches**: ADC1, ADC_ETC, HELD, mean_, restless
- **fails**: gives up on the self measurement after a million looks: values then carry a small offset
- calls: put
- called by: panel_start

### v_adc

`int v_adc(int n)`  (line 109)

- **needs**: n 0 to 10
- **gives**: the settled value of that knob or pedal, 0 to 255 in steps of one
- **touches**: nothing
- **fails**: 0 for any other n
- calls: nothing of ours
- called by: cal_create, exp_start, panel_scan

### v_adc_moved

`int v_adc_moved(int n)`  (line 110)

- **needs**: v_adc_init(); called for each input at a steady pace (panel_scan, every 10 ms)
- **gives**: 1 when the settled value changed: at once from four steps on, a smaller move only when it lasts 21 calls; v_adc() then gives the new one
- **touches**: HELD, mean_, restless of that input
- **fails**: 0 for an n outside 0 to 10
- calls: nothing of ours
- called by: panel_scan

### v_pit_init

`void v_pit_init(int n)`  (line 117)

- **needs**: v_clocks(); n not used
- **gives**: all four periodic timers stopped, not chained, their marks cleared; the timer interrupt is on at level 12
- **touches**: PIT, NVIC
- **fails**: never
- calls: irq_on, put
- called by: panel_start

### v_pit_go

`void v_pit_go(int n, uint32_t us, void *fn)`  (line 118)

- **needs**: v_pit_init(); n 0 to 3, us above 0; fn lives as long as the timer runs
- **gives**: fn is called from the interrupt every us microseconds. Only timer 0 has a function: one is kept
- **touches**: that timer, pit_
- **fails**: a timer other than 0 runs but calls nothing
- calls: nothing of ours
- called by: panel_start

### irq_pit

`void irq_pit(void)`  (line 119)

- **needs**: entered by the timer interrupt
- **gives**: every timer that is due is marked as seen; timer 0's function has run once
- **touches**: PIT flags, what the function touches
- **fails**: never
- calls: nothing of ours
- runs in an interrupt

### v_gpt_init

`void v_gpt_init(int n)`  (line 120)

- **needs**: v_clocks(); n not used
- **gives**: the general timer is stopped, counts the 24 MHz crystal, starts again at its mark, no interrupt
- **touches**: GPT1
- **fails**: never
- calls: nothing of ours
- called by: panel_start

### v_gpt_at

`int v_gpt_at(int n, uint32_t ticks)`  (line 121)

- **needs**: v_gpt_go(); ticks of 24 MHz
- **gives**: the next period lasts that many ticks; 0
- **touches**: GPT1 compare register
- **fails**: -1 for 0 ticks, nothing changed
- calls: nothing of ours
- called by: clock_tick

### v_gpt_go

`void v_gpt_go(int n, uint32_t us, void *fn)`  (line 122)

- **needs**: v_gpt_init(); us above 0
- **gives**: fn is called from an interrupt at level 4 every us microseconds, exact to a tick of 24 MHz
- **touches**: GPT1, gpt_, NVIC
- **fails**: never
- calls: irq_on, put
- called by: panel_start

### irq_gpt

`void irq_gpt(void)`  (line 123)

- **needs**: entered by the general timer
- **gives**: the mark is cleared and the function has run once
- **touches**: GPT1 status, what the function touches
- **fails**: without a function only the mark is cleared
- calls: nothing of ours
- runs in an interrupt

### v_lcd_init

`void v_lcd_init(uint32_t *buffer, int x)`  (line 126)

- **needs**: v_clocks(), v_pins(); buffer: 480 x 272 words, aligned to 64, in SDRAM that is not cached with write back; x not used
- **gives**: the display is fed from that memory about 58 times a second; its interrupt is on at level 12
- **touches**: LCDIF, NVIC
- **fails**: stands still if the controller never leaves its reset
- calls: irq_on
- called by: panel_start

### irq_lcd

`void irq_lcd(void)`  (line 132)

- **needs**: entered by the display controller
- **gives**: the marks that came are cleared
- **touches**: LCDIF status
- **fails**: never
- calls: nothing of ours
- runs in an interrupt

### lcd_show

`void lcd_show(uint32_t *buffer)`  (line 133)

- **needs**: buffer as for v_lcd_init(), completely drawn
- **gives**: from the next picture on that memory is shown; the old one may still be read until then
- **touches**: LCDIF next buffer
- **fails**: never
- calls: nothing of ours
- called by: frame

### v_pwm

`int v_pwm(int ch, const uint32_t *how)`  (line 135)

- **needs**: ch not used; how[0]: frequency in Hz (2000 here), how[1] is not used
- **gives**: the backlight's timer runs, centered pulses, light 0 until v_light()
- **touches**: FlexPWM1, submodule 2
- **fails**: never; how[0] of 0 would divide by zero
- calls: set16
- called by: data

### v_light

`int v_light(int which, int percent)`  (line 140)

- **needs**: v_pwm(); percent 0 to 100, which not used
- **gives**: the backlight has that share of time from the next period; returns 0
- **touches**: FlexPWM1 submodule 2 values
- **fails**: never; more than 100 is not caught here, state.c limits it
- calls: set16
- called by: bright_set, settings_apply

### v_uart

`int v_uart(void *port, const void *how)`  (line 146)

- **needs**: v_clocks(), v_pins(); port, how not used
- **gives**: the MIDI socket sends and receives 31250 bits a second, both rings empty, interrupt on at level 12; returns 0
- **touches**: LPUART1, the rings
- **fails**: never
- calls: irq_on, put
- called by: boot

### irq_uart

`void irq_uart(void)`  (line 149)

- **needs**: entered by the serial port
- **gives**: bytes that came are in the ring, bytes that wait have gone out as far as there is room; in_new tells that a pause followed
- **touches**: LPUART1, the rings, in_new
- **fails**: bytes that find the ring full (256) are lost
- calls: put
- runs in an interrupt

### v_uart_new

`int v_uart_new(void *port)`  (line 154)

- **needs**: v_uart()
- **gives**: 1 once after new bytes came and the line went quiet, else 0
- **touches**: in_new
- **fails**: never
- calls: v_lock, v_unlock
- called by: main_step

### v_uart_in

`int v_uart_in(void *port, void *to, int room)`  (line 155)

- **needs**: v_uart(); room bytes at to
- **gives**: how many bytes were taken out of the ring, in order
- **touches**: to, in_got
- **fails**: 0 when nothing waits
- calls: nothing of ours
- called by: main_step

### v_din

`int v_din(void *port, const uint8_t *m, int n)`  (line 156)

- **needs**: v_uart(); n bytes at m
- **gives**: how many bytes went into the outgoing ring; they are sent by the interrupt
- **touches**: the ring, LPUART1 control; interrupts off for a moment
- **fails**: less than n when the ring is full; the rest is the caller's
- calls: put, v_lock, v_unlock
- called by: midi_out

### sit

`static void sit(uint32_t us)`  (line 160)

- **needs**: v_timer(); us up to 27000
- **gives**: at least us microseconds have gone by
- **touches**: nothing
- **fails**: never
- calls: cycles
- called by: audio_start, bus_byte, bus_start, bus_stop

### wire

`static void wire(uint32_t pin, int on)`  (line 161)

- **needs**: pin: SCL or SDA, set as an output
- **gives**: the wire is high or low
- **touches**: GPIO1
- **fails**: never; not safe against an interrupt that writes GPIO1
- calls: put
- called by: audio_start, bus_byte, bus_start, bus_stop

### bus_start

`static void bus_start(void)`  (line 162)

- **needs**: both wires outputs
- **gives**: a start on the converters' two wire bus: data falls while the clock is high, the clock is low afterwards
- **touches**: GPIO1
- **fails**: never
- calls: sit, wire
- called by: tell_, v_there

### bus_stop

`static void bus_stop(void)`  (line 163)

- **needs**: the clock low
- **gives**: a stop: data rises while the clock is high; the bus is free
- **touches**: GPIO1
- **fails**: never
- calls: sit, wire
- called by: tell_, v_there

### bus_byte

`static int bus_byte(uint32_t b)`  (line 164)

- **needs**: after bus_start(); b: 8 bits
- **gives**: the byte is out, highest bit first; 0 when somebody confirmed it, 1 when not
- **touches**: GPIO1; the data pin is an input for the confirmation and an output again afterwards
- **fails**: 1: nobody there
- calls: put, sit, wire
- called by: tell_, v_there

### v_there

`int v_there(void *bus, int at)`  (line 165)

- **needs**: v_pins(), both wires high; at: address of a converter, bus not used
- **gives**: 0 when a converter answers to that address, -1 when none does
- **touches**: the bus
- **fails**: -1
- calls: bus_byte, bus_start, bus_stop
- called by: codecs

### tell_

`static void tell_(uint32_t at, uint32_t reg, uint32_t v)`  (line 166)

- **needs**: as v_there()
- **gives**: the register of that converter has the value v
- **touches**: the converter
- **fails**: stops silently at the first byte that is not confirmed
- calls: bus_byte, bus_start, bus_stop
- called by: audio_start, codecs

### codecs

`static void codecs(void)`  (line 167)

- **needs**: audio_start() has set the pins that choose addresses
- **gives**: the three input converters, whichever of the two kinds is fitted, run at 44.1 kHz, 32 bits, the first giving the clock
- **touches**: the converters
- **fails**: when neither kind answers nothing is set, and there is no sound
- calls: tell_, v_there
- called by: audio_start

### channel

`static void channel(uint32_t n, uint32_t source, uint32_t from, uint32_t from_step, uint32_t from_back, uint32_t to, uint32_t to_step, uint32_t to_back, uint32_t words)`  (line 178)

- **needs**: the DMA stopped for n; addresses aligned to 4, from/to in memory the DMA reaches and no cache hides
- **gives**: channel n waits for its source and goes round for ever, telling at the half and at the end
- **touches**: DMA registers and settings of channel n, DMAMUX
- **fails**: never
- calls: put
- called by: audio_start, setup_item

### irq_dma

`void irq_dma(void)`  (line 183)

- **needs**: entered at each half of a block in either direction
- **gives**: SOUND + 0x24 says where the block that came lies, + 0x28 which one to fill; the audio interrupt is asked for after a block came
- **touches**: DMA marks, SOUND, PendSV
- **fails**: never; a block that was not finished in time is overwritten, which frame.c counts
- calls: nothing of ours
- runs in an interrupt

### audio_start

`int audio_start(void)`  (line 187)

- **needs**: v_clocks(), v_pins(), v_cache(), v_timer(), called once with interrupts on
- **gives**: converters, serial audio port and both DMA channels run; from now on the audio interrupt comes every 64 frames, at the lowest priority of all; sound starts in silence; 0
- **touches**: SAI1, DMA, pins of the sound lines, both converters, the DMA buffers, NVIC
- **fails**: returns 0 also when no converter answered: then nothing moves
- calls: channel, codecs, irq_on, memset, put, sit, tell_, wire
- called by: boot

## engine/editor.c

### u16

`static int u16(const uint8_t *p)`  (line 12)

- **needs**: 2 bytes at p
- **gives**: the number they make, low byte first
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: patch_from, record, u32

### u32

`static uint32_t u32(const uint8_t *p)`  (line 12)

- **needs**: 4 bytes at p
- **gives**: the number they make, low byte first
- **touches**: nothing
- **fails**: never
- calls: u16
- called by: f32, patch_from, record

### f32

`static float f32(const uint8_t *p)`  (line 12)

- **needs**: 4 bytes at p
- **gives**: the float they make
- **touches**: nothing
- **fails**: may be no number: those who use it check
- calls: u32
- called by: patch_from, record

### begin

`static void begin(int kind, int size)`  (line 13)

- **needs**: room in the answer (1600 bytes in all)
- **gives**: a record of that kind and size begins; size bytes must follow
- **touches**: out_, reply_
- **fails**: not checked: the largest answer, a patch with its scenes, has 1560 bytes
- calls: nothing of ours
- called by: commands, drums_block, e_loop, feet_block, geq_block, patch_block, record, settings_block, state_block, stored, type_block

### b1

`static void b1(int v)`  (line 14)

- **needs**: begin()
- **gives**: one byte more
- **touches**: out_
- **fails**: never
- calls: nothing of ours
- called by: b2, feet_block, letters, name_, patch_block, record, settings_block

### b2

`static void b2(int v)`  (line 14)

- **needs**: begin()
- **gives**: two bytes more, low first
- **touches**: out_
- **fails**: never
- calls: b1
- called by: b4, drums_block, patch_block, record, settings_block, state_block, stored, type_block

### b4

`static void b4(uint32_t v)`  (line 14)

- **needs**: begin()
- **gives**: four bytes more, low first
- **touches**: out_
- **fails**: never
- calls: b2
- called by: bf, feet_block, patch_block, record, settings_block

### bf

`static void bf(float v)`  (line 14)

- **needs**: begin()
- **gives**: a float more
- **touches**: out_
- **fails**: never
- calls: b4
- called by: geq_block, patch_block, record

### letters

`static void letters(const char *s, int n)`  (line 15)

- **needs**: begin(); s ends with a zero or has n letters
- **gives**: n bytes more: the text, then zeros
- **touches**: out_
- **fails**: never
- calls: b1
- called by: patch_block, record

### name_

`static void name_(const char *s, int n)`  (line 15)

- **needs**: as letters()
- **gives**: the same, the last byte always 0
- **touches**: out_
- **fails**: never
- calls: b1
- called by: record, type_block

### send

`static void send(void)`  (line 16)

- **needs**: begin() and what belongs to it
- **gives**: the answer is on its way
- **touches**: out_, the editor's queue
- **fails**: nothing without an answer; see editor_tell()
- calls: editor_tell
- called by: record, stored

### settings_block

`static void settings_block(void)`  (line 19)

- **needs**: nothing
- **gives**: the record of the settings, 72 bytes as the original editor knows it
- **touches**: out_
- **fails**: never
- calls: b1, b2, b4, begin, master_get
- called by: record

### drums_block

`static void drums_block(void)`  (line 23)

- **needs**: nothing
- **gives**: the drums' record
- **touches**: out_
- **fails**: never
- calls: b2, begin, drum_index
- called by: e_loop, record

### state_block

`static void state_block(void)`  (line 24)

- **needs**: nothing
- **gives**: drums on, patch changed, page of the treadle
- **touches**: out_
- **fails**: never
- calls: b2, begin
- called by: record

### geq_block

`static void geq_block(void)`  (line 24)

- **needs**: nothing
- **gives**: the 31 values of the global EQ
- **touches**: out_
- **fails**: never
- calls: begin, bf
- called by: record

### feet_block

`static void feet_block(int row)`  (line 25)

- **needs**: row 0 to 2
- **gives**: the functions of one footswitch layout
- **touches**: out_
- **fails**: never
- calls: b1, b4, begin, foot_get
- called by: record

### type_block

`static void type_block(int n)`  (line 26)

- **needs**: n 0 to 19
- **gives**: one of the patch types' names
- **touches**: out_
- **fails**: never
- calls: b2, begin, name_
- called by: record

### variant_of

`static int variant_of(int slot, uint32_t id)`  (line 29)

- **needs**: nothing
- **gives**: which effect of the block has that number
- **touches**: nothing
- **fails**: 0 when none has
- calls: fx_find

### patch_block

`static void patch_block(const patch_t *p, int stored, const scenes_t *sc_)`  (line 30)

- **needs**: a patch at p, scenes at sc_
- **gives**: the records of a whole patch in the original order, ours for the scenes behind them
- **touches**: out_
- **fails**: never
- calls: b1, b2, b4, begin, bf, letters, memcpy, sc_good
- called by: record

### patch_from

`static void patch_from(const uint8_t *r, int left, int n)`  (line 41)

- **needs**: left bytes of records at r
- **gives**: rec_ is patch n as the records say; what they leave out is as in an empty patch
- **touches**: rec_
- **fails**: a record that is cut short ends it; orders and numbers that make no sense are left out
- calls: copy, f32, memcpy, memset, patch_empty, u16, u32
- called by: record

### stored

`static void stored(int n)`  (line 56)

- **needs**: rec_ is a whole patch
- **gives**: it is in the flash as n, loaded anew when it is on show, and the editor is told whether it worked
- **touches**: the flash, the patch on show
- **fails**: the answer says 1 when the flash did not take it
- calls: b2, begin, patch_select, record_put, send
- called by: record

### to_updater

`void to_updater(void)`  (line 60)

- **needs**: main loop
- **gives**: does not return: silent for half a second, caches written back and off, the updater's word set, restart
- **touches**: all of the pedal
- **fails**: never
- calls: master_set, v_wait
- called by: record

### one_setting

`static void one_setting(int sub, int v, int set)`  (line 67)

- **needs**: sub as the original message 0x1008 numbers them; set or ask
- **gives**: the setting is as asked, or its value on its way
- **touches**: see each setting's function
- **fails**: unknown numbers do nothing
- calls: auto_cab_set, aux_usb_set, bank_direct_set, cab_drop, cap_drop, clock_out, clock_out_set, clock_source_set, exp2_foot_set, foot_mode_set, geq_on_set, go, input_level_set, input_type_set, jack_mode_set, master_get, midi_ch_set, midi_source_set, mon_level_set, no_cab_set, patch_select, rec_level_set, rec_wet_set, reset_start, tell, view_set
- called by: record

### patch_setting

`static void patch_setting(int sub, int v, int set)`  (line 81)

- **needs**: sub 0 to 6
- **gives**: a patch setting set or told
- **touches**: see each function
- **fails**: others do nothing
- calls: loop_level_set, loop_mode_set, pan_set, tell, tempo_set, vol_set
- called by: record

### our_setting

`static int our_setting(int k)`  (line 90)

- **needs**: k 0 to 11
- **gives**: the value of a setting their message has no place for
- **touches**: nothing
- **fails**: another k gives the last one
- calls: bright, exp_curve, jack_mode, midi_knob_channel, midi_transport, mute_moving, scheme_get, sleep_get, usb_legacy
- called by: record

### our_setting_put

`static void our_setting_put(int k, int v)`  (line 91)

- **needs**: nothing
- **gives**: set, held at the ends of its range
- **touches**: see each function
- **fails**: values that make no sense change nothing
- calls: bright_set, drum_follow_set, exp_curve_set, jack_mode_set, lim, midi_knob_channel_set, midi_transport_set, mute_moving_set, scheme_set, sleep_set, tuner_ref_set, usb_legacy_set
- called by: record

### record

`static int record(uint8_t *r, int left, int kind)`  (line 95)

- **needs**: a record at r with left bytes there, kind GET or SET_
- **gives**: it is carried out or answered; how many bytes it took. 0x3010 to 0x3013 are the boot loader's place: look, copy out, stage another, offer it (bootarea.c)
- **touches**: what it asks for
- **fails**: one that is longer than what is there is left out with all behind it; unknown kinds and those that would write raw flash do nothing; a boot loader is written by nobody but the one who stands at the pedal
- calls: b1, b2, b4, begin, bf, boot_offer, cab_empty, cab_name, cab_put, cab_rename, cap_data, cap_empty, cap_name, cap_put, cap_rename, copy, crc32, ctrl_tell, drum_bpm_set, drum_index, drum_index_set, drum_on_set, drum_vol_set, drums_block, exp_max_set, exp_min_set, exp_set, exp_tell, f32, feet_block, foot_get, foot_set, fx_find, fx_select, geq_block, geq_put, go, health_look, knob_at, knob_put, knobs_quiet, letters, log_write, master_get, memcpy, memset, name_, one_setting, order_tell, our_setting, our_setting_put, patch_block, patch_empty, patch_from, patch_load, patch_name_of, patch_put, patch_select, patch_setting, patch_touch, quick_set, quick_tell, record_put, sc_many, scene_alike, scene_all_set, scene_copy, scene_name_set, scene_remove, scene_set, scenes_pack, scenes_read, scenes_unpack, send, settings_block, slot_on, slot_set, speed_run, state_block, stored, tell, to_updater, type_block, u16, u32, v_lock, v_unlock, window_fresh
- called by: message, proc

### message

`static void message(uint8_t *m, int n, int kind)`  (line 148)

- **needs**: n bytes of records at m, 64 zeros behind them
- **gives**: all are carried out in order
- **touches**: see record()
- **fails**: never
- calls: record
- called by: editor_poll

## engine/frame.c

### bq

`static inline __attribute__((always_inline)) float bq(bq_t *q, float x, float b0, float b1, float b2, float a1, float a2)`  (line 28)

- **needs**: q: the filter's memory; numbers of a stable filter
- **gives**: the filtered sample
- **touches**: the memory at q
- **fails**: a number that is none stays in the memory: outputs() clears it
- calls: nothing of ours
- called by: inputs, outputs

### gain_db

`static FAST2 float gain_db(int d)`  (line 34)

- **needs**: nothing
- **gives**: the factor for d dB, held within -20 to 20
- **touches**: nothing
- **fails**: never
- calls: dsp_exp2
- called by: e_frame, inputs, outputs, proc

### toward

`static FAST1 float toward(float a, float b)`  (line 35)

- **needs**: a what is, b what is wanted
- **gives**: a quarter of the way nearer, b itself when it is close
- **touches**: nothing
- **fails**: never
- calls: absf
- called by: e_frame, inputs, outputs

### design

`static FAST2 void design(band_t *b, int kind)`  (line 38)

- **needs**: b->now holds frequency, Q and gain; kind 0 to 7: low cut, low shelf, five bells, ... 7 high cut
- **gives**: the filter's numbers, exactly those of the usual formulas at low frequencies too
- **touches**: b
- **fails**: never within the ranges state.c allows
- calls: dsp_db_to_A, dsp_exp2, eq_tan_half
- called by: ctl, equalise, proc, restart, step, update

### equalise

`static FAST2 void equalise(float *x)`  (line 46)

- **needs**: the audio interrupt; x 64 frames in pairs
- **gives**: the global EQ and its level are on x; bands go on, off and move without a click
- **touches**: x, band, eq_out
- **fails**: a band that runs away starts anew from silence; with all off nothing is computed
- calls: absf, design, dsp_log2
- called by: e_frame

### switching

`static __attribute__((noinline)) void switching(proc_t *run, unsigned s, uint8_t on, float *x, float *dry, const uint32_t *beat)`  (line 75)

- **needs**: the audio interrupt; effect s goes on or off
- **gives**: over four blocks from one sound to the other; before going on it runs unheard for 8 blocks, an amplifier 32
- **touches**: x, sw[s], the effect's memory
- **fails**: never
- calls: nothing of ours
- called by: dipping, effect

### dipping

`static __attribute__((noinline)) void dipping(proc_t *run, unsigned s, uint8_t on, float *x, float *dry, const uint32_t *beat)`  (line 83)

- **needs**: the audio interrupt; a scene moved knobs of effect s that click
- **gives**: two blocks down, the new values, two blocks still, four up: 12 ms for this effect alone
- **touches**: x, dp[s], sw[s], G.knob[s], e_dip
- **fails**: never; an effect that is off takes the values at once
- calls: switching
- called by: effect

### effect

`static FAST2 void effect(unsigned s, float *x, float *dry, const uint32_t *beat)`  (line 93)

- **needs**: the audio interrupt; s a block
- **gives**: its effect has run over x (64 frames in pairs), dry is the guitar before the chain, beat the length of a beat in ms; its cycles are counted. A block in e_spare is passed over
- **touches**: x, the effect's memory, e_cost, e_cost_top, cost_peak
- **fails**: nothing for a block without an effect. An effect that never returns stops the pedal
- calls: dipping, switching
- called by: e_frame

### relief

`static __attribute__((noinline)) void relief(float ms)`  (line 103)

- **needs**: the audio interrupt at the end of a block; ms: the time it took
- **gives**: while the mean over some 64 blocks is above 94 percent of the time there is, one effect more is left out: the one chosen last if it is on and takes over 40000 cycles, else the dearest; never wah or volume. A block switched off is forgotten
- **touches**: e_spare, e_last, e_busy
- **fails**: nothing left to take out: the pedal stays too busy
- calls: nothing of ours
- called by: e_frame

### peak_take

`int peak_take(int s)`  (line 109)

- **needs**: slot 0 to 10; the screen, not the audio interrupt
- **gives**: the effect's dearest block since the last call, per cent of a block's time
- **touches**: cost_peak (0 again)
- **fails**: a block that ends between reading and clearing is missed; the next one counts
- calls: nothing of ours
- called by: over_create, over_run

### loop_out

`static inline void loop_out(float *x, float *send)`  (line 110)

- **needs**: 64 frames at x
- **gives**: the left side is what the FX loop sends
- **touches**: send
- **fails**: never
- calls: nothing of ours
- called by: e_frame

### ease

`static inline float ease(float a, float b)`  (line 112)

- **needs**: a what is, b what is wanted
- **gives**: a tenth of the way nearer, b when it is close
- **touches**: nothing
- **fails**: never
- calls: absf
- called by: loop_in

### loop_in

`static inline void loop_in(float *x, const float *ret, int mode)`  (line 113)

- **needs**: the FX loop's return in the right side of ret; mode 0 beside, 1 in place, 2 and 3 off
- **gives**: mixed into x, from one way to another in a glide of about 40 ms
- **touches**: x, lp_dry, lp_wet
- **fails**: never
- calls: ease
- called by: e_frame

### pretend

`static __attribute__((noinline)) void pretend(float *x, float *in)`  (line 121)

- **needs**: while the editor measures
- **gives**: four plucked chords, half a second each, in place of the guitar
- **touches**: x, in
- **fails**: never
- calls: absf
- called by: e_frame

### inputs

`static FAST1 void inputs(const int32_t *r, const float *down, float *x, float *in, float *aux, float *send, float ret)`  (line 126)

- **needs**: r a block from the converters, down what the computer sends
- **gives**: x and in: guitar (level set, highs put right) with the computer's lane, in's right side the FX return, aux the AUX; the highest sample kept for the editor's meter and for the display's
- **touches**: x, in, aux, send (cleared), f.in, f.ret, f.k, e_in_top, e_in_peak
- **fails**: never
- calls: bq, gain_db, toward
- called by: e_frame

### input_take

`float input_take(int *over)`  (line 138)

- **needs**: the display, once a frame; over a place for one word
- **gives**: the guitar's highest sample since the last call, behind the Input level setting, 1 is the end; over: 1 when the converter itself was at its end (.985 of it, as in the editor)
- **touches**: e_in_peak (0 again), over
- **fails**: never
- calls: nothing of ours
- called by: meter_step

### outputs

`static FAST2 void outputs(int32_t *o, const float *down, float *up, float *x, const float *aux, const float *send, float level)`  (line 139)

- **needs**: x the whole sound; o the half of the output buffer that is ours now
- **gives**: converters and the computer's last two lanes have it: volume, AUX, the computer's sound, highs put right; meters kept
- **touches**: o, up, f, meter, e_peak, e_over and their twins
- **fails**: a filter that ran away starts anew; beyond the converters' end the whole numbers are held there by the core, and e_over says so
- calls: absf, bq, gain_db, toward
- called by: e_frame

### shut

`static uint32_t shut(void)`  (line 154)

- **needs**: nothing
- **gives**: interrupts off; what was, for open_()
- **touches**: PRIMASK
- **fails**: never
- calls: v_lock
- called by: usb_in, usb_out

### open_

`static void open_(uint32_t w)`  (line 154)

- **needs**: w from shut()
- **gives**: interrupts as before
- **touches**: PRIMASK
- **fails**: never
- calls: v_unlock
- called by: usb_in, usb_out

### glide

`static inline void glide(float *g, const float *to, int n)`  (line 155)

- **needs**: n levels at g and to
- **gives**: each 0.002 nearer
- **touches**: the n levels at g
- **fails**: never; ends within 0.002 of its goal
- calls: nothing of ours
- called by: compact, ctl, doubler, proc, rk, usb_in, usb_out, voice#2, voice#3, voice#4, voice#5, way

### usb_out

`FAST2 void usb_out(const float *x)`  (line 156)

- **needs**: the audio interrupt; x 64 frames of six lanes
- **gives**: they are in the ring for the computer, volumes applied
- **touches**: the ring, its count, the levels at 0x2026688c
- **fails**: when the computer does not fetch, the oldest are written over
- calls: glide, open_, shut
- called by: e_frame

### usb_in

`FAST2 void usb_in(float *x)`  (line 161)

- **needs**: the audio interrupt; room for 64 frames of four lanes at x
- **gives**: what the computer sent, volumes applied
- **touches**: x, the ring's count, the levels at 0x202668a4
- **fails**: silence when nothing came; when too little came the last sample is held
- calls: glide, open_, shut
- called by: e_frame

### mine

`static inline int32_t *mine(void)`  (line 173)

- **needs**: the DMA runs
- **gives**: the half of the output buffer that does not play next
- **touches**: nothing
- **fails**: 0 when the DMA's place makes no sense: e_frame() then takes the one irq_dma() named
- calls: nothing of ours
- called by: e_frame

### left

`static FAST2 void left(const int32_t *o, uint32_t t0)`  (line 174)

- **needs**: o from mine(), t0 the block's start
- **gives**: the DMA has left that half
- **touches**: nothing
- **fails**: goes on after a quarter of a block in any case
- calls: nothing of ours
- called by: e_frame

### e_frame

`__attribute__((section( ))) void e_frame(void)`  (line 175)

- **needs**: the audio interrupt, every 64 frames, below all others; its own arrays take 2.8 KB of stack
- **gives**: one block from the converters to the converters, through all that is on; the CPU figures are kept
- **touches**: the sound's buffers, f, G.fade, the figures at 0x2025f360, e_spare
- **fails**: too much work: the next block comes late and is heard as a gap; relief() takes effects out within a quarter of a second, actions.c warns the user
- calls: e_loop, e_tuner, effect, equalise, gain_db, inputs, left, loop_in, loop_out, mine, outputs, pretend, relief, toward, usb_in, usb_out
- runs in an interrupt

## engine/host.c

### module

`static uint8_t *module(int slot, int v)`  (line 9)

- **needs**: nothing
- **gives**: effect v of block slot in the library, the first one for a v there is not
- **touches**: nothing
- **fails**: 0 without a library or for a wrong slot
- calls: nothing of ours
- called by: knob_name, load, rings

### variant

`static int variant(int slot)`  (line 13)

- **needs**: slot 0 to 10
- **gives**: which module the block needs: all cabinets share one
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: engine_apply, knob_count, knob_name, knob_of, knob_put, rings

### knob_of

`static const knob_t *knob_of(int slot, int k)`  (line 14)

- **needs**: nothing
- **gives**: the description of knob k of the effect in the block
- **touches**: nothing
- **fails**: 0 when there is none
- calls: variant
- called by: amp_knob, knob_max, knob_min, knob_name, knob_put, knob_step, knob_words, place, rings, sc_partner, synced

### place

`static int place(int slot, int k)`  (line 15)

- **needs**: nothing
- **gives**: where the knob's value lies in the patch, 0 to 14
- **touches**: nothing
- **fails**: 0 when there is no such knob
- calls: knob_of
- called by: exp_tell, knob_raw, knob_set, knob_staged, proc, quick_tell, sc_partner, scene_knob

### knob_count

`int knob_count(int slot)`  (line 17)

- **needs**: nothing
- **gives**: how many knobs the effect has
- **touches**: nothing
- **fails**: 0 for a wrong slot or no library
- calls: variant
- called by: amp_knob, chosen, fx_select, item_knob, pages, param_name, rings, sc_partner, turn, whole

### knob_name

`int knob_name(int slot, int k, char *to, int len)`  (line 18)

- **needs**: len letters at to
- **gives**: 0; its name
- **touches**: the text at to
- **fails**: -1 and an empty text
- calls: copy, knob_of, module, variant
- called by: amp_event, draw_edit, item_knob, outside, param_name

### knob_staged

`float knob_staged(int slot, int k)`  (line 19)

- **needs**: nothing
- **gives**: its value in the patch
- **touches**: nothing
- **fails**: 0 for a wrong slot
- calls: place

### knob_raw

`static float knob_raw(int slot, int k)`  (line 20)

- **needs**: slot 0 to 10
- **gives**: its value in the patch
- **touches**: nothing
- **fails**: never
- calls: place
- called by: knob_get, knob_put, knob_turn, rings, synced

### synced

`static int synced(int slot, int k)`  (line 21)

- **needs**: nothing
- **gives**: 1 when it is a time and its Sync knob is on: its value is then a number of BEATS
- **touches**: nothing
- **fails**: 0 without that knob
- calls: knob_of, knob_raw
- called by: knob_max, knob_min, knob_step, knob_words

### knob_get

`float knob_get(int slot, int k)`  (line 22)

- **needs**: nothing
- **gives**: its value
- **touches**: nothing
- **fails**: 0 for wrong numbers
- calls: knob_raw
- called by: cost_now, item_knob, knob_text, path_late, value

### knob_min

`float knob_min(int slot, int k)`  (line 23)

- **needs**: nothing
- **gives**: the least it may be now
- **touches**: nothing
- **fails**: 0 without that knob
- calls: knob_of, synced
- called by: bound, exp_set, fx_select, item, item_knob, knob_part, knob_put, turned

### knob_max

`float knob_max(int slot, int k)`  (line 24)

- **needs**: nothing
- **gives**: the most it may be now; 10 for a time in beats
- **touches**: nothing
- **fails**: 0 without that knob
- calls: knob_of, synced
- called by: bound, exp_set, fx_select, item, item_knob, knob_part, knob_put, turned

### knob_step

`static float knob_step(int slot, int k)`  (line 25)

- **needs**: nothing
- **gives**: what one click changes
- **touches**: nothing
- **fails**: 0 without that knob
- calls: knob_of, synced
- called by: turned

### amp_knob

`int amp_knob(int slot, int role)`  (line 26)

- **needs**: role as the effect's table names it
- **gives**: the first knob with that role
- **touches**: nothing
- **fails**: -1 when it has none
- calls: knob_count, knob_of
- called by: amp_event

### knob_at

`int knob_at(int slot, int v, int at)`  (line 27)

- **needs**: nothing
- **gives**: which knob of effect v has its value at place at
- **touches**: nothing
- **fails**: 0 when none has
- calls: nothing of ours
- called by: record

### knob_place

`int knob_place(int slot, int v, int k)`  (line 28)

- **needs**: nothing
- **gives**: where knob k of effect v has its value
- **touches**: nothing
- **fails**: 0 without that knob
- calls: nothing of ours
- called by: chosen, patch_empty

### knob_start

`float knob_start(int slot, int v, int k)`  (line 29)

- **needs**: nothing
- **gives**: the value it starts with
- **touches**: nothing
- **fails**: -1
- calls: nothing of ours
- called by: chosen, knob_put, patch_empty

### knob_range

`int knob_range(int slot, int v, int k, void *to)`  (line 31)

- **needs**: 20 bytes at to
- **gives**: 0; range, step, start and kind of knob k of effect v
- **touches**: the memory at to
- **fails**: -1 without that effect; a wrong k gives the first knob
- calls: nothing of ours

### nth

`static const char *nth(const char *s, int n)`  (line 40)

- **needs**: s texts with zeros between, more than n
- **gives**: the n-th
- **touches**: nothing
- **fails**: runs on for an n too large: callers limit it
- calls: nothing of ours
- called by: in_words, knob_words

### number

`static int number(char *to, float v, int digits, const char *unit, int len)`  (line 41)

- **needs**: len letters at to, digits 0 to 2
- **gives**: v rounded to that many digits, with its unit
- **touches**: the text at to
- **fails**: beyond 2e9 it stays there
- calls: copy
- called by: in_units, in_words

### in_words

`static int in_words(float v, int unit, char *to, int len)`  (line 46)

- **needs**: unit as the effect's table says
- **gives**: the value as the display shows it: a word, Off, kHz, or a number with its unit
- **touches**: the text at to
- **fails**: an unknown unit gives a whole number
- calls: copy, lim, nth, number
- called by: item_knob, knob_words, now_title, turn

### in_units

`int in_units(float v, int digits, const char *unit, char *to, int len)`  (line 54)

- **needs**: see number()
- **gives**: the same for others
- **touches**: the text at to
- **fails**: see number()
- calls: number
- called by: geq_text

### knob_words

`int knob_words(float v, int slot, int k, char *to, int len)`  (line 55)

- **needs**: nothing
- **gives**: v in the words of that knob, a note's length when it is in beats
- **touches**: the text at to
- **fails**: -1 and an empty text without that knob
- calls: copy, in_words, knob_of, lim, nth, synced
- called by: knob_text

### knob_text

`int knob_text(int slot, int k, char *to, int len)`  (line 56)

- **needs**: nothing
- **gives**: its present value in words
- **touches**: the text at to
- **fails**: as knob_words()
- calls: knob_get, knob_words
- called by: value

### quick_tell

`void quick_tell(int n)`  (line 59)

- **needs**: n 0 to 2
- **gives**: the editor knows what quick knob n turns
- **touches**: the editor's queue
- **fails**: see editor_tell()
- calls: editor_tell, place
- called by: fx_select, quick_set, record

### exp_tell

`void exp_tell(int page, int n)`  (line 60)

- **needs**: nothing
- **gives**: the editor knows what place n of that page moves
- **touches**: the editor's queue
- **fails**: nothing for wrong numbers
- calls: editor_tell, place
- called by: bound, exp_set, fx_select, knob_put, record

### patch_touch

`void patch_touch(int on)`  (line 64)

- **needs**: nothing
- **gives**: the patch counts as changed, or not; told once
- **touches**: G.changed
- **fails**: nothing when it is so already
- calls: tell
- called by: bound, chain_move, ctrl_has_set, ctrl_press, drum_bpm_set, exp1_page_set, exp_set, fx_select, knob_put, loop_level_set, loop_mode_set, loop_pos_set, pan_set, patch_save and 10 more

### rings

`void rings(void)`  (line 66)

- **needs**: after a change of effects, knobs or switches
- **gives**: e_rings says which effects let their echoes ring when they go off
- **touches**: e_rings
- **fails**: never
- calls: knob_count, knob_of, knob_raw, module, variant
- called by: scene_set, slots_heard

### knob_set

`void knob_set(float v, int slot, int k)`  (line 69)

- **needs**: v within its range
- **gives**: the value is in the patch and heard with the next block, unless a patch is loading
- **touches**: G.p.knob, G.knob
- **fails**: a wrong slot changes nothing
- calls: place
- called by: knob_put

### knob_tell

`static void knob_tell(int slot, int i)`  (line 70)

- **needs**: slot, place i
- **gives**: the editor knows the value
- **touches**: the editor's queue
- **fails**: see editor_tell()
- calls: editor_tell
- called by: knob_put, scene_set

### knobs_quiet

`void knobs_quiet(int on)`  (line 72)

- **needs**: nothing
- **gives**: while on, knob_put() does not tell the editor: it turned the knob itself
- **touches**: hush_
- **fails**: never
- calls: nothing of ours
- called by: record

### knob_put

`void knob_put(float v, int slot, int k, int mark)`  (line 73)

- **needs**: main loop; mark 1 when a hand, MIDI or the editor turned it, 0 for a pedal
- **gives**: the value, held within the range, is heard and told; with mark the scenes and the patch know of the change; switching Sync gives the time its usual value and pedals on it its new range
- **touches**: G.p, G.knob, sc
- **fails**: nothing for a knob there is not; no number becomes the start value
- calls: cab_knob, exp_tell, knob_max, knob_min, knob_of, knob_raw, knob_set, knob_start, knob_tell, limf, patch_touch, scene_all, scene_turned, variant
- called by: exp_page_apply, knob_part, knob_turn, record, scene_set

### knob_part

`void knob_part(float part, int slot, int k)`  (line 83)

- **needs**: part 0 to 1
- **gives**: the knob stands that far along its range
- **touches**: see knob_put()
- **fails**: wrong numbers change nothing
- calls: knob_max, knob_min, knob_put
- called by: amp_event, control, whole

### turned

`static float turned(float v, int slot, int k, int n)`  (line 84)

- **needs**: v a value, n clicks
- **gives**: where that many clicks lead; several at once go further on knobs with a long way
- **touches**: nothing
- **fails**: v for a knob without a step; may lie outside the range, knob_put() holds it
- calls: knob_max, knob_min, knob_step
- called by: knob_far, knob_turn

### knob_far

`float knob_far(float v, int slot, int k, int n)`  (line 87)

- **needs**: as turned()
- **gives**: the same for others
- **touches**: nothing
- **fails**: as turned()
- calls: turned
- called by: exp_max_turn, exp_min_turn

### knob_turn

`void knob_turn(int slot, int k, int n)`  (line 88)

- **needs**: main loop
- **gives**: the knob n clicks further
- **touches**: see knob_put()
- **fails**: wrong numbers change nothing
- calls: knob_put, knob_raw, turned
- called by: control, turn, turn_quick

### fx_count

`int fx_count(int slot)`  (line 91)

- **needs**: nothing
- **gives**: how many effects the block has to choose from
- **touches**: nothing
- **fails**: 0 without a library or for a wrong slot
- calls: cabs
- called by: engine_apply, fx_find, fx_select, list_fill

### fx_id

`uint32_t fx_id(int slot, int v)`  (line 92)

- **needs**: nothing
- **gives**: the number of effect v that never changes, as patches keep it
- **touches**: nothing
- **fails**: 0 without that effect
- calls: cab_id
- called by: about, chosen, fx_find, fx_select, is_nam, patch_empty, sc_jumps, slot_none

### fx_find

`int fx_find(int slot, uint32_t id)`  (line 93)

- **needs**: nothing
- **gives**: which effect of the block has that number
- **touches**: nothing
- **fails**: -1 when none has
- calls: fx_count, fx_id
- called by: patch_select, record, variant_of

### fx_now

`int fx_now(int slot)`  (line 94)

- **needs**: nothing
- **gives**: the effect in the block
- **touches**: nothing
- **fails**: 0 for a wrong slot
- calls: nothing of ours
- called by: act_event, cost_now, draw_edit, draw_list, draw_over, edit_event, in_words, is_nam, list_fill, now_title, path_late, sim_cost, slot_none, turn and 1 more

### slot_none

`int slot_none(int s)`  (line 95)

- **needs**: nothing
- **gives**: 1 when the block holds the first effect of its list, which passes the sound on and is shown as None; known by its number, whatever its name in this edition
- **touches**: nothing
- **fails**: 0 for cabinet and volume, which have none
- calls: fx_id, fx_now
- called by: act_run, allowed, ctrl_lit, draw_edit, draw_home, draw_move, empty_switch, foot, path_late

### fx_name

`int fx_name(int slot, int v, char *to, int len)`  (line 96)

- **needs**: len letters at to
- **gives**: 0; its name
- **touches**: the text at to
- **fails**: -1 and "?" or "Invalid"
- calls: cab_name, cabs, copy
- called by: fx_title

### fx_category

`int fx_category(int slot, int v, char *to, int len)`  (line 100)

- **needs**: len letters at to
- **gives**: 0; its group
- **touches**: the text at to
- **fails**: -1 and "?" or "Invalid"
- calls: cab_class, cabs, copy
- called by: draw_edit, draw_list

### go

`void go(int todo, int fresh)`  (line 105)

- **needs**: todo 1 order, levels, switches, 2 effects too; fresh 2: only effects that changed start anew
- **gives**: the sound fades out and engine_apply() does it; two calls add up to the larger one
- **touches**: G.todo, G.fresh, G.hush; interrupts off for a moment
- **fails**: never
- calls: v_lock, v_unlock
- called by: chain_move, data, edit_event, engine_set, fx_select, input_type_set, loop_pos_set, one_setting, patch_select, record

### chosen

`static void chosen(int slot, int v)`  (line 106)

- **needs**: v an effect of the block
- **gives**: the block has it with its usual values; told
- **touches**: G.p, G.now, sc
- **fails**: never
- calls: cab_knob, editor_tell, fx_id, knob_count, knob_place, knob_start, scene_slot_new
- called by: fx_select

### fx_select

`void fx_select(int slot, int v)`  (line 111)

- **needs**: main loop
- **gives**: effect v is in the block, its cabinet with it if that is chosen; quick knobs and pedals that no longer fit are moved to its first knob; loaded behind a fade; patch changed; it is the first to go if the time does not last
- **touches**: G.p, G.now, G.todo, e_last
- **fails**: nothing for the effect that is there (by place and by number: None chosen where an unknown effect was clears its number) or wrong numbers
- calls: cab_of, chosen, exp_tell, fx_count, fx_id, go, knob_count, knob_max, knob_min, patch_touch, quick_tell, wah_gone
- called by: edit_event, record

### load

`static int load(int slot, int v)`  (line 132)

- **needs**: the sound is silent, G.run 0; slot 0 to 10
- **gives**: 0; the module's code and data are at their places, caches in order, MODULE leads to it
- **touches**: the block's room in the three memories, MODULE
- **fails**: -1 for a module that is not ours or too large: the block stays empty
- calls: memcpy, module
- called by: ctl, engine_apply, proc, start

### engine_apply

`void engine_apply(void)`  (line 139)

- **needs**: main loop
- **gives**: once the fade is through: order, levels, switches and, if asked for, effects as the patch says; then the sound comes back
- **touches**: G, the rooms, the modules' memory; the converter's input switches
- **fails**: waits for the next call while it fades; an effect that cannot be loaded leaves its block without one
- calls: cab_data, fx_count, load, v_input, v_lock, v_unlock, variant
- called by: main_step

## engine/looper.c

### step_back

`static void step_back(void)`  (line 16)

- **needs**: live counts the passes that sound
- **gives**: the newest pass is silent, together with the short end that ran on behind it
- **touches**: live
- **fails**: nothing when none is left
- calls: nothing of ours
- called by: commands

### step_on

`static void step_on(void)`  (line 17)

- **needs**: all counts the passes that exist
- **gives**: the next silent pass sounds again, with its short end
- **touches**: live
- **fails**: nothing when all sound
- calls: nothing of ours
- called by: commands

### end_over

`static void end_over(void)`  (line 18)

- **needs**: an overdub ends
- **gives**: when it went on for less than a quarter of the loop behind a whole round, this rest belongs to the pass before
- **touches**: join
- **fails**: never
- calls: nothing of ours
- called by: commands

### two

`static inline float two(int e)`  (line 19)

- **needs**: e -126 to 127
- **gives**: 2 to the power e
- **touches**: nothing
- **fails**: other values give no number that means anything
- calls: nothing of ours
- called by: add, add_ramp, proc, put

### put

`static void put(int u, const float *x)`  (line 20)

- **needs**: u a unit within the memory; 32 samples at x
- **gives**: they lie there as 16 bits with an exponent of their own, rounded, none wraps round
- **touches**: LOOP_MEM, ex[u]
- **fails**: values beyond 2 to the 74th are held at the end
- calls: absf, two
- called by: audio_start, begin, bus_byte, channel, e_loop, flash_start, fx_fault, fx_give, fx_take, irq_uart, pll, seam, store, usb_answer and 16 more

### add

`static void add(int u, float *x, float g)`  (line 21)

- **needs**: u a unit that was written; 32 samples at x
- **gives**: the unit times g is added to x
- **touches**: the 32 samples at x
- **fails**: never
- calls: two
- called by: fetch, finish, proc, seam, store

### add_ramp

`static void add_ramp(int u, float *x, float g, float dg)`  (line 22)

- **needs**: as add()
- **gives**: the same with a gain that goes on by dg each sample
- **touches**: the 32 samples at x
- **fails**: never
- calls: two
- called by: fetch

### retag

`static void retag(int u, int t)`  (line 24)

- **needs**: u within the memory, t a pass or 0
- **gives**: the unit belongs to pass t, both counts are right
- **touches**: tag[u], count
- **fails**: never
- calls: nothing of ours
- called by: begin, e_loop, finish, store

### forget

`static void forget(void)`  (line 26)

- **needs**: nothing
- **gives**: the looper has no passes; the tags are cleared by the next calls of sweep()
- **touches**: count, alive, slot_of, lay_g, live, all, pass, clean
- **fails**: never
- calls: nothing of ours
- called by: begin, e_loop, loop_init

### sweep

`static void sweep(void)`  (line 27)

- **needs**: once a block
- **gives**: up to 8192 more tags are cleared: all of them after 31 blocks, before the shortest loop can close
- **touches**: tag, clean
- **fails**: never
- calls: nothing of ours
- called by: begin, e_loop, loop_init

### spu

`static int spu(void)`  (line 28)

- **needs**: a loop
- **gives**: how many units one copy of the loop takes
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: fetch, store

### full

`static int full(void)`  (line 29)

- **needs**: nothing
- **gives**: the longest loop in units of 32 frames: half the memory in stereo choice, all of it in long mono
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: commands, e_loop

### new_pass

`static void new_pass(void)`  (line 32)

- **needs**: an overdub begins or goes on behind a whole round
- **gives**: it has a number nothing carries and a copy of its own; what was undone is gone; when no copy is free the oldest pass gives way and is added to the loop as it is recorded over
- **touches**: alive, hist, slot_of, lay_g, join, live, all, pass
- **fails**: pass 0 when there is only one copy or no number: then the sound is added to the loop itself and cannot be undone
- calls: nothing of ours
- called by: commands, e_loop

### fetch

`static void fetch(int t, float x[2][U])`  (line 43)

- **needs**: t a unit of the loop; x cleared
- **gives**: all that sounds there is added to x, passes that were switched fade over four units
- **touches**: x, lay_g
- **fails**: never
- calls: add, add_ramp, spu
- called by: ctl, e_loop, eight_bit, rk

### store

`static void store(int t, float x[2][U])`  (line 51)

- **needs**: t a unit of the loop; x what was played, faded
- **gives**: it is part of the pass under way; what an old pass still had there was added to the loop first
- **touches**: LOOP_MEM, tags, loud
- **fails**: never
- calls: absf, add, put, retag, spu
- called by: e_loop, save_event

### reverse

`static void reverse(float *x)`  (line 61)

- **needs**: 32 samples
- **gives**: in turned order
- **touches**: the 32 samples
- **fails**: never
- calls: nothing of ours
- called by: e_loop

### latch

`static void latch(void)`  (line 62)

- **needs**: the sound is silent
- **gives**: speed and direction as asked for
- **touches**: rev, half
- **fails**: never
- calls: nothing of ours
- called by: commands, e_loop, finish

### to

`static void to(int s)`  (line 63)

- **needs**: s a state
- **gives**: that is the state
- **touches**: state
- **fails**: never
- calls: nothing of ours
- called by: begin, commands, e_loop, finish

### seam

`static void seam(int t, float x[2][U])`  (line 66)

- **needs**: t below SEAM, x the sound after the end of the recording
- **gives**: the last note rings on, faded over the start of the loop
- **touches**: the first 8 units
- **fails**: never
- calls: add, put
- called by: e_loop, finish

### finish

`static void finish(int len)`  (line 67)

- **needs**: a recording of got units; len the length it shall have, 1 to got
- **gives**: the loop has that length, as many copies as fit, its end runs into its start, and it plays (or stands still if that was asked)
- **touches**: L, slots, at, tail, tags, state
- **fails**: never
- calls: add, latch, retag, seam, to
- called by: e_loop

### begin

`static void begin(const float *in, int with_pre)`  (line 74)

- **needs**: the audio interrupt, state empty
- **gives**: recording runs, one or two lanes; with_pre: with the four units before the first note, so its start is there
- **touches**: all of the looper's state
- **fails**: never
- calls: drums_beat, forget, put, retag, sweep, to
- called by: commands, drums_block, e_loop, feet_block, geq_block, patch_block, record, settings_block, state_block, stored, type_block

### commands

`static void commands(const float *in)`  (line 80)

- **needs**: once a block
- **gives**: what screens, switches and MIDI have asked for is done, as far as the state allows; a recording that shall end on the beat gets its end
- **touches**: state and what goes with it; the command byte is cleared
- **fails**: commands the state does not allow are dropped
- calls: begin, drums_beat, end_over, full, latch, new_pass, step_back, step_on, to
- called by: e_loop

### e_loop

`int e_loop(float *in, float *out, int n, int after)`  (line 100)

- **needs**: from the audio interrupt twice a block: after 0 before the effects, 1 behind them; in, out 64 frames in pairs
- **gives**: out holds what the looper plays, faded where it starts, stops or turns; behind the effects the drums are added to in; the control bytes show state, place and length; 0
- **touches**: LOOP_CTL, LOOP_MEM, all of the looper's state, in (drums only)
- **fails**: silence when it is not its turn
- calls: absf, begin, clock_block, commands, drums_beat, drums_block, drums_nudge, fetch, finish, forget, full, latch, new_pass, put, retag, reverse, seam, store, sweep, to
- called by: e_frame

### loop_step

`void loop_step(int back)`  (line 141)

- **needs**: main loop
- **gives**: undo (back) or redo of one pass with the next block
- **touches**: steps
- **fails**: nothing when there is none
- calls: nothing of ours
- called by: loop_event

### loop_layers

`int loop_layers(int *redo)`  (line 142)

- **needs**: room at redo
- **gives**: how many passes can be undone, and at redo how many redone
- **touches**: the number at redo
- **fails**: never; may be a block old
- calls: nothing of ours
- called by: draw_loop

### loop_pending

`int loop_pending(void)`  (line 143)

- **needs**: nothing
- **gives**: 1 while a recording waits for the beat to end
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_loop, loop_lamps

### loop_init

`void loop_init(void)`  (line 144)

- **needs**: once at start, before the audio interrupt
- **gives**: the looper is empty
- **touches**: all of its state
- **fails**: never
- calls: forget, sweep
- called by: boot

## engine/midi.c

### call_old

`static void call_old(int kind, int port, int ch, uint8_t *m, int n)`  (line 10)

- **needs**: a whole message on the normal channel
- **gives**: midi_rest() has it
- **touches**: see there
- **fails**: never
- calls: midi_rest
- called by: whole

### out

`static void out(int port, const uint8_t *m, int n)`  (line 11)

- **needs**: port 0 socket, 1 USB; n bytes at m
- **gives**: sent
- **touches**: see midi_out()
- **fails**: see midi_out()
- calls: midi_out
- called by: midi_drums, system_, whole

### source_ok

`static int source_ok(int port)`  (line 12)

- **needs**: port 0 or 1
- **gives**: 1 when that input counts
- **touches**: nothing
- **fails**: never
- calls: midi_source
- called by: system_, whole

### clock_from

`static int clock_from(void)`  (line 13)

- **needs**: nothing
- **gives**: the chosen source of the clock
- **touches**: nothing
- **fails**: never
- calls: clock_source
- called by: tick

### tempo_now

`static int tempo_now(void)`  (line 14)

- **needs**: nothing
- **gives**: the patch's tempo
- **touches**: nothing
- **fails**: never
- calls: tempo_get
- called by: tick

### tempo_put

`static void tempo_put(int bpm)`  (line 15)

- **needs**: bpm from a clock
- **gives**: set as coming from outside
- **touches**: see tempo_set()
- **fails**: see tempo_set()
- calls: tempo_set
- called by: tick

### drums_go

`static void drums_go(int on)`  (line 16)

- **needs**: nothing
- **gives**: drums on or off
- **touches**: see drum_on_set()
- **fails**: never
- calls: drum_on_set
- called by: system_

### clock_block

`void clock_block(void)`  (line 18)

- **needs**: the audio interrupt, once a block
- **gives**: cycles() knows the block's number and start
- **touches**: blk, blk_at
- **fails**: never
- calls: nothing of ours
- called by: e_loop

### cycles

`static uint32_t cycles(void)`  (line 19)

- **needs**: v_timer(), the audio interrupt runs
- **gives**: time in cycles of 600 MHz, whole over blocks
- **touches**: nothing
- **fails**: goes round after 7.1 seconds: differences only
- calls: nothing of ours
- called by: clock_fine, clock_phase, sit, tick, v_wait

### clock_block#2

`void clock_block(void)`  (line 24)

- **needs**: the PC's version for the checks, not in the pedal
- **gives**: nothing
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: e_loop

### midi_knob_channel

`int midi_knob_channel(void)`  (line 26)

- **needs**: nothing
- **gives**: the channel on which every knob has a controller, 0 off
- **touches**: nothing
- **fails**: 0 for a number we do not know
- calls: nothing of ours
- called by: our_setting, setup_item, setup_turn, whole

### midi_knob_channel_set

`void midi_knob_channel_set(int c)`  (line 27)

- **needs**: c 0 to 16
- **gives**: set and kept
- **touches**: a byte of the settings
- **fails**: never; not checked here
- calls: nothing of ours
- called by: our_setting_put, setup_turn

### midi_transport

`int midi_transport(void)`  (line 28)

- **needs**: nothing
- **gives**: bit 0 start and stop are obeyed, bit 1 are sent
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: midi_drums, our_setting, setup_item, setup_turn, system_

### midi_transport_set

`void midi_transport_set(int b)`  (line 29)

- **needs**: b 0 to 3
- **gives**: set and kept
- **touches**: a byte of the settings
- **fails**: never
- calls: nothing of ours
- called by: our_setting_put, setup_turn

### line

`static float line(int p, float *late)`  (line 34)

- **needs**: p an input with at least 6 ticks
- **gives**: cycles from tick to tick, by the straight line through the last 48, late ones left out; at late how late the last came
- **touches**: the number at late
- **fails**: with too few points the last good line, 0 at first: tick() checks what it makes of it
- calls: nothing of ours
- called by: tick

### tick

`static void tick(int p)`  (line 39)

- **needs**: a clock tick on input p has just come
- **gives**: its time is kept; from the 13th on the tempo follows, 40 to 250, calmly
- **touches**: ck, e_clock_bpm, e_tick*, the tempo
- **fails**: ticks of a source that was not chosen only count for themselves; a tempo outside 30 to 260 is left out
- calls: clock_from, cycles, line, tempo_now, tempo_put
- called by: edit_run, home_run, system_

### clock_fine

`float clock_fine(int bpm)`  (line 48)

- **needs**: bpm as shown
- **gives**: the clock's own tempo with its fraction while it runs and agrees, else bpm
- **touches**: e_clock_bpm, 0 after 0.2 s without a tick
- **fails**: never
- calls: cycles
- called by: drums_block

### clock_phase

`void clock_phase(void)`  (line 49)

- **needs**: the audio interrupt, once a block
- **gives**: the drums a little nearer to the clock's beat; far off: they jump to the next beat that fits
- **touches**: the drums' place
- **fails**: nothing without a clock, a start or drums
- calls: cycles, drums_beat, drums_nudge
- called by: drums_block

### system_

`static void system_(int p, uint8_t *m, int n)`  (line 52)

- **needs**: a system message m of n bytes on input p
- **gives**: passed on to both outputs; ticks keep time; start, continue and stop move the drums when that is chosen
- **touches**: see tick()
- **fails**: others are only passed on
- calls: drums_go, midi_transport, out, source_ok, tick
- called by: whole

### midi_drums

`void midi_drums(int drums_on)`  (line 58)

- **needs**: drums_on 1 when they have just started
- **gives**: start or stop is sent when that is chosen
- **touches**: the outputs
- **fails**: nothing while a clock from outside rules
- calls: midi_transport, out
- called by: drums_block

### whole

`static void whole(int p, uint8_t *m, int n)`  (line 60)

- **needs**: a whole message m, 3 bytes there
- **gives**: on the knob channel controller 11 * block + knob moves that knob over its range; system messages see system_(); all others midi_rest()
- **touches**: see those
- **fails**: controllers without a knob are only passed on
- calls: call_old, knob_count, knob_part, midi_knob_channel, out, source_ok, system_
- called by: e_midi, e_usb, fetch

### e_midi

`int e_midi(int port, const uint8_t *b, int n)`  (line 68)

- **needs**: n bytes at b as they came, in any pieces; port 0 or 1
- **gives**: every whole message in them is carried out, running status and ticks in between understood; n
- **touches**: rx[port], see whole()
- **fails**: SysEx is left out; data without a status too
- calls: whole
- called by: main_step

### e_usb

`void e_usb(uint8_t *m, int n)`  (line 80)

- **needs**: a whole message of USB MIDI
- **gives**: carried out
- **touches**: see whole()
- **fails**: one that begins without a status byte is left out
- calls: whole
- called by: editor_poll

## engine/panel.c

### ui_post

`void ui_post(int type, int idx, int act, int val)`  (line 14)

- **needs**: from anywhere, interrupts too
- **gives**: the event waits for ui_poll(), in order
- **touches**: ev_, ev_in; interrupts off for a moment
- **fails**: with 64 waiting it is lost
- calls: v_lock, v_unlock
- called by: midi_rest, panel_scan, said

### screen_register

`void screen_register(int id, void *make, void *leave, void *run)`  (line 15)

- **needs**: id 0 to 31, functions as they are called here
- **gives**: that screen exists
- **touches**: scr
- **fails**: another id is not taken
- calls: nothing of ours
- called by: check_register, more_register, panel_start, ui_register

### screen_binds

`void screen_binds(const bind_t *t, int n)`  (line 16)

- **needs**: n events at t; from the screen's make
- **gives**: the screen on show hears these first
- **touches**: local
- **fails**: more than 128 are cut
- calls: lim, memcpy
- called by: enter

### screen_rate

`void screen_rate(int hz)`  (line 16)

- **needs**: nothing
- **gives**: screens run hz times a second
- **touches**: every
- **fails**: 10 for 0 or less
- calls: nothing of ours
- called by: enter

### screen_before

`int screen_before(void)`  (line 16)

- **needs**: nothing
- **gives**: the screen that was on show before this one
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: bank_leave, midi_leave, setup_create

### common_binds

`void common_binds(const bind_t *t, int n)`  (line 17)

- **needs**: n events at t; once at start
- **gives**: what no screen wants goes to these
- **touches**: common
- **fails**: more than 256 are cut
- calls: lim, memcpy
- called by: act_register

### common_run

`void common_run(void *f)`  (line 17)

- **needs**: f lives for ever
- **gives**: f runs before each round of a screen
- **touches**: layer
- **fails**: never
- calls: nothing of ours
- called by: act_register

### screen_go

`void screen_go(int id, void *arg)`  (line 18)

- **needs**: main loop
- **gives**: the old screen has left, screen id is made with arg and on show
- **touches**: NOW, before, local, the screens' shared memory
- **fails**: nothing for the screen on show, a wrong id or one that is not registered
- calls: leave, make
- called by: act_event, act_run, bank_leave, boot_event, boot_offer, cal_event, check_event, drums_event, edit_event, feet_event, geq_event, home_event, loop_event, midi_leave and 13 more

### screen_back

`void screen_back(void *arg)`  (line 19)

- **needs**: main loop
- **gives**: the screen before is on show
- **touches**: see screen_go()
- **fails**: see screen_go()
- calls: screen_go
- called by: bank_leave, midi_leave

### screen_first

`void screen_first(int id)`  (line 19)

- **needs**: once at start
- **gives**: screen id is on show, nothing was left
- **touches**: NOW, before
- **fails**: never
- calls: make
- called by: panel_start

### find

`static int find(const bind_t *t, int n, const ev_t *e)`  (line 20)

- **needs**: n binds at t
- **gives**: 0 when a function took the event, 1 when its place is taken without one or it did not want it, 2 when nobody has it
- **touches**: what the function touches
- **fails**: never
- calls: nothing of ours
- called by: edit_event, follow, proc, ui_poll

### ui_poll

`void ui_poll(void)`  (line 21)

- **needs**: main loop
- **gives**: all events are handed out in order; the layer below and the screen have run if it is time
- **touches**: what they touch
- **fails**: never
- calls: find, millis
- called by: main_step

### said

`static void said(int k, int act)`  (line 33)

- **needs**: the timer interrupt; k a key, 0x80 more for a pair
- **gives**: the event is posted under the key's number, the display stays awake
- **touches**: the events, quiet_
- **fails**: see ui_post()
- calls: ui_post
- called by: key_step

### key_step

`static void key_step(int k, int down)`  (line 34)

- **needs**: the timer interrupt, every 10 ms for a key that is or was down
- **gives**: pressed (after 30 ms), held, repeating, let go, alone or as a pair with its neighbor, each told once. Footswitches make a pair within 0.18 s, BACK and SAVE within a second
- **touches**: key_[k], and its partner's
- **fails**: never; a press under 30 ms does not count
- calls: said
- called by: panel_scan

### turned_by

`static int turned_by(int i)`  (line 57)

- **needs**: every 0.1 s; i 0 to 3
- **gives**: clicks since the last time, 4 counts each; a knob that stopped between two clicks for a second is put on the nearer one
- **touches**: enc_[i]
- **fails**: never
- calls: v_enc_at
- called by: panel_scan

### lit_

`static void lit_(int n, int colour)`  (line 65)

- **needs**: n below LAMPS
- **gives**: its pins stand for that color with the next v_shift()
- **touches**: the outputs' memory
- **fails**: never
- calls: v_out
- called by: lamps_step, led

### led

`void led(int n, int colour, int blinks, int rate)`  (line 66)

- **needs**: n 0 to 18, color 1 red + 2 green + 4 blue; blinks 0 steady, 65535 for ever; rate: at 60 one change in half a second
- **gives**: the lamp does so
- **touches**: lamp[n], the outputs' memory; interrupts off for a moment
- **fails**: another n changes nothing
- calls: lit_, v_lock, v_unlock
- called by: act_run, bank_create, check_exit, check_run, loop_create, loop_event, loop_lamps, midi_create, over_create, t_leds, tuner_create

### lamps_step

`static void lamps_step(int ms)`  (line 67)

- **needs**: the timer interrupt; ms since the last call
- **gives**: blinking lamps go on
- **touches**: lamp, the outputs' memory
- **fails**: never
- calls: lit_
- called by: panel_scan

### display_on

`void display_on(int on)`  (line 70)

- **needs**: from the timer interrupt, or at start before it runs
- **gives**: the display is lit or dark
- **touches**: output 43
- **fails**: never
- calls: v_out, v_shift
- called by: boot, panel_scan

### panel_scan

`void panel_scan(void)`  (line 71)

- **needs**: the timer interrupt, every 10 ms; v_shift() has nobody else then
- **gives**: keys, knobs, pedals that moved are posted, lamps blink, the display goes dark after the time set and comes back at any touch
- **touches**: what those touch
- **fails**: never
- calls: display_on, key_step, lamps_step, turned_by, ui_post, v_adc, v_adc_moved, v_shift
- runs in an interrupt

### clock_tick

`void clock_tick(void)`  (line 79)

- **needs**: the second timer's interrupt
- **gives**: a tick is sent where wanted, 24 to the beat, the next one timed so that no part of a tick is lost over time
- **touches**: the outputs, the timer
- **fails**: never; tempo is kept above 0 by state.c
- calls: clock_out, midi_out, tempo_get, v_gpt_at
- runs in an interrupt

### start_leave

`static int start_leave(uint8_t *c)`  (line 84)

- **needs**: the start picture is on show
- **gives**: it is left
- **touches**: see start_exit() in more.c
- **fails**: never
- calls: start_exit

### panel_start

`void panel_start(void)`  (line 85)

- **needs**: data() done; once at start
- **gives**: screen black, display fed, all screens and events registered, the start picture on show, keys, knobs, pedals and clock are looked at from now on
- **touches**: the frame buffers, all of the above
- **fails**: never
- calls: act_register, memset, millis, screen_first, screen_register, ui_register, v_adc_init, v_enc_at, v_enc_init, v_enc_load, v_gpt_go, v_gpt_init, v_lcd_init, v_pit_go, v_pit_init
- called by: boot

## engine/reset.c

### reset_

`__attribute__((naked, used, section( ))) void reset_(void)`  (line 5)

- **needs**: jumped to by the boot loader through vector 1 (0x4e8 bends here); nothing else is assumed
- **gives**: vectors at 0, the stack at 0x20008000, floating point on with small numbers as zero, on in begin_()
- **touches**: VTOR, MSP, CPACR, FPSCR, PRIMASK
- **fails**: never
- calls: nothing of ours

### begin_

`__attribute__((used, noreturn)) INSIDE void begin_(void)`  (line 8)

- **needs**: from reset_(); runs from the code memory, uses no memory that is not set yet
- **gives**: watchdogs off, caches in order, all memory that counts on being zero is zero, no interrupt of the updater left; on in boot()
- **touches**: watchdogs, SysTick, caches and MPU, three stretches of memory, NVIC
- **fails**: never
- calls: boot, irq_clean, set16, v_cache, v_unlock, ways

## engine/scenes.c

### sc_live

`static float sc_live(int i)`  (line 13)

- **needs**: i 0 to 165: block * 15 + place, 165 the volume
- **gives**: the value on show
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: sc_keep, scene_turned, scenes_unpack

### sc_own

`static int sc_own(int i)`  (line 14)

- **needs**: as sc_live()
- **gives**: 1 when the scenes have values of their own there
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: sc_drop, sc_keep, sc_tidy, scene_knob, scene_set, scene_turned, scenes_pack, scenes_unpack

### sc_drop

`static void sc_drop(int i)`  (line 15)

- **needs**: as sc_live()
- **gives**: all scenes share the value on show
- **touches**: sc.own, sc.n
- **fails**: nothing when they did already
- calls: sc_own
- called by: sc_tidy, scene_slot_new, scene_turned

### sc_many

`static int sc_many(void)`  (line 16)

- **needs**: nothing
- **gives**: 1 when more than one scene is in use
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: record, scene_alike, scene_knob, scene_many, scene_remove, scene_step, scene_turned, scenes_pack, scenes_unpack

### sc_keep

`static void sc_keep(void)`  (line 17)

- **needs**: nothing
- **gives**: switches and own values on show are kept in the scene they belong to
- **touches**: sc
- **fails**: never
- calls: sc_live, sc_own
- called by: sc_tidy, scene_copy, scene_set

### sc_tidy

`static void sc_tidy(void)`  (line 20)

- **needs**: nothing
- **gives**: knobs that stand alike in all scenes take no place any more
- **touches**: sc
- **fails**: never
- calls: sc_drop, sc_keep, sc_own
- called by: scene_turned, scenes_pack

### sc_partner

`static int sc_partner(int i)`  (line 21)

- **needs**: as sc_live()
- **gives**: the Sync knob's place for a time, the time's for a Sync knob
- **touches**: nothing
- **fails**: -1 when it has none
- calls: knob_count, knob_of, place
- called by: scene_turned

### scene_turned

`void scene_turned(int slot, int at)`  (line 24)

- **needs**: before a knob changes by hand, MIDI or editor; slot 11 the volume
- **gives**: from now on every scene has its own value there, or, while "all scenes" is on, none has
- **touches**: sc
- **fails**: nothing with one scene; when 24 knobs have their own already this one is changed in all, and scene_full() says so once
- calls: sc_drop, sc_live, sc_many, sc_own, sc_partner, sc_tidy
- called by: knob_put, scene_alike, vol_set

### scene_slot_new

`void scene_slot_new(int slot)`  (line 30)

- **needs**: an effect was changed
- **gives**: its knobs have no own values
- **touches**: sc
- **fails**: never
- calls: sc_drop
- called by: chosen

### scene_now

`int scene_now(void)`  (line 31)

- **needs**: nothing
- **gives**: the scene on show, 0 to 3
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: act_run, foot, item, item_knob, scene_chip, scene_hash, turn

### scene_used

`int scene_used(int n)`  (line 31)

- **needs**: nothing
- **gives**: 1 when scene n is in use
- **touches**: nothing
- **fails**: 0 for a wrong n
- calls: nothing of ours

### scene_many

`int scene_many(void)`  (line 31)

- **needs**: nothing
- **gives**: 1 when more than one is in use
- **touches**: nothing
- **fails**: never
- calls: sc_many
- called by: item, scene_chip, scene_hash

### scene_full

`int scene_full(void)`  (line 32)

- **needs**: nothing
- **gives**: 1 once after a knob found no place
- **touches**: sc.full
- **fails**: never
- calls: nothing of ours
- called by: tick

### scene_owns

`int scene_owns(void)`  (line 32)

- **needs**: nothing
- **gives**: how many knobs have own values, up to 24
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: item

### scene_all

`int scene_all(void)`  (line 33)

- **needs**: nothing
- **gives**: 1 while changes count for all scenes
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: item, knob_put, vol_set

### scene_all_set

`void scene_all_set(int on)`  (line 33)

- **needs**: main loop
- **gives**: on or off, told
- **touches**: sc.all
- **fails**: never
- calls: tell
- called by: record, turn

### scene_knob

`int scene_knob(int slot, int k)`  (line 34)

- **needs**: nothing
- **gives**: 1 when that knob (slot 11: the volume) has own values
- **touches**: nothing
- **fails**: 0 for wrong numbers
- calls: place, sc_many, sc_own
- called by: item, item_knob, scene_set

### scene_name

`int scene_name(int n, char *to)`  (line 35)

- **needs**: 9 letters at to
- **gives**: its name, or "Scene n"; 1 when it is one the user gave
- **touches**: the text at to
- **fails**: a wrong n gives the first
- calls: copy
- called by: foot, item, scene_chip, scene_hash

### scene_name_set

`void scene_name_set(int n, const char *s)`  (line 36)

- **needs**: s ends with a zero
- **gives**: the name, 8 letters, spaces at its end cut; patch changed
- **touches**: sc.name
- **fails**: a wrong n changes nothing
- calls: copy, memcpy, patch_touch
- called by: record

### sc_jumps

`static uint32_t sc_jumps(int s)`  (line 37)

- **needs**: s 0 to 10
- **gives**: bits of the knobs of its effect that click when they jump
- **touches**: nothing
- **fails**: all knobs for an effect the table does not know: they are muted rather than clicked
- calls: fx_id
- called by: scene_set

### scene_set

`void scene_set(int n)`  (line 38)

- **needs**: main loop
- **gives**: scene n is on show, made as a copy when it was not in use: switches, loop, volume and own knobs all between two blocks of sound; knobs that would click change in a dip of 12 ms; pedals keep their place; told
- **touches**: G.p, G, sc, e_dip; interrupts are off while the values change
- **fails**: nothing for the scene on show or a wrong n
- calls: ctrl_tell, foot, knob_put, knob_tell, linked, rings, sc_jumps, sc_keep, sc_own, scene_knob, slots_heard, tell, v_lock, v_unlock
- called by: act, control, record, scene_step, turn

### scene_step

`void scene_step(int d)`  (line 51)

- **needs**: d 1 or -1
- **gives**: the next scene in use is on show
- **touches**: see scene_set()
- **fails**: with one in use the next one is made
- calls: sc_many, scene_set
- called by: act, control, scene_remove

### scene_remove

`void scene_remove(int n)`  (line 52)

- **needs**: main loop
- **gives**: scene n is no longer in use; told, patch changed
- **touches**: sc
- **fails**: nothing for the last one or one that is not in use
- calls: memset, patch_touch, sc_many, scene_step, tell
- called by: record

### scene_copy

`void scene_copy(int n)`  (line 53)

- **needs**: main loop
- **gives**: scene n is as the one on show; told, patch changed
- **touches**: sc
- **fails**: nothing for the one on show
- calls: patch_touch, sc_keep, tell
- called by: record

### scene_alike

`void scene_alike(int slot, int at)`  (line 54)

- **needs**: main loop
- **gives**: that knob stands in all scenes as it does now
- **touches**: sc
- **fails**: nothing for wrong numbers or one scene
- calls: patch_touch, sc_many, scene_turned
- called by: record

### sc_good

`static int sc_good(const scenes_t *b)`  (line 57)

- **needs**: a block of 380 bytes
- **gives**: 1 when it is one of ours and fits together
- **touches**: nothing
- **fails**: 0
- calls: nothing of ours
- called by: patch_block, record_put, scenes_read, scenes_unpack

### scenes_pack

`int scenes_pack(scenes_t *b)`  (line 58)

- **needs**: room at b
- **gives**: 1 and the scenes as they lie in the flash; values keep 24 of their 32 bits
- **touches**: the memory at b, sc tidied
- **fails**: 0 and zeros when there is nothing worth keeping
- calls: memcpy, memset, sc_many, sc_own, sc_tidy
- called by: patch_put, record

### scenes_unpack

`void scenes_unpack(const scenes_t *b)`  (line 62)

- **needs**: the patch on show is loaded
- **gives**: the scenes are those of b
- **touches**: sc
- **fails**: a block that is not good gives one scene; values that make no sense are taken from the patch
- calls: memcpy, memset, sc_good, sc_live, sc_many, sc_own
- called by: record, scenes_open

### scenes_read

`int scenes_read(int n, scenes_t *to)`  (line 68)

- **needs**: room at to
- **gives**: 1 and the scenes of patch n as stored
- **touches**: the memory at to
- **fails**: 0 and zeros
- calls: log_read, memset, sc_good
- called by: record, scenes_open

### scenes_open

`void scenes_open(int n)`  (line 69)

- **needs**: patch n is loaded
- **gives**: its scenes are there
- **touches**: sc
- **fails**: as scenes_unpack()
- calls: scenes_read, scenes_unpack
- called by: patch_select

### record_put

`int record_put(int n, const record_t *r)`  (line 70)

- **needs**: n 0 to 255; main loop
- **gives**: patch and scenes are in the flash; not 0
- **touches**: the flash
- **fails**: 0 when it did not take them
- calls: log_write, sc_good
- called by: patch_put, record, stored

### patch_put

`int patch_put(int n)`  (line 71)

- **needs**: n 0 to 255; main loop
- **gives**: the patch on show with its scenes is stored as n; not 0
- **touches**: the flash
- **fails**: 0 when it did not take them
- calls: record_put, scenes_pack
- called by: patch_save, record

## engine/speed.c

### sp_none

`PIECE(sp_none, 1, " nop\n")`  (line 15)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 1 times: nop. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_alu

`PIECE(sp_alu, 8, " adds r3, r3, #1\n adds r4, r4, #1\n adds r5, r5, #1\n adds r6, r6, #1\n")`  (line 16)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 8 times: adds. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_add

`PIECE(sp_add, 4, " vadd.f32 s0, s31, s30\n vadd.f32 s1, s31, s30\n vadd.f32 s2, s31, s30\n vadd.f32 s3, s31, s30\n vadd.f32 s4, s31, s30\n vadd.f32 s5, s31, s30`  (line 17)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vadd.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_mul

`PIECE(sp_mul, 4, " vmul.f32 s0, s31, s30\n vmul.f32 s1, s31, s30\n vmul.f32 s2, s31, s30\n vmul.f32 s3, s31, s30\n vmul.f32 s4, s31, s30\n vmul.f32 s5, s31, s30`  (line 18)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vmul.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_fma

`PIECE(sp_fma, 4, " vfma.f32 s0, s31, s30\n vfma.f32 s1, s31, s30\n vfma.f32 s2, s31, s30\n vfma.f32 s3, s31, s30\n vfma.f32 s4, s31, s30\n vfma.f32 s5, s31, s30`  (line 19)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vfma.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_addmul

`PIECE(sp_addmul, 4, " vadd.f32 s0, s31, s30\n vmul.f32 s1, s31, s30\n vadd.f32 s2, s31, s30\n vmul.f32 s3, s31, s30\n vadd.f32 s4, s31, s30\n vmul.f32 s5, s31, `  (line 20)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vadd.f32, vmul.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_fmaadd

`PIECE(sp_fmaadd, 4, " vfma.f32 s0, s31, s30\n vadd.f32 s1, s31, s30\n vfma.f32 s2, s31, s30\n vadd.f32 s3, s31, s30\n vfma.f32 s4, s31, s30\n vadd.f32 s5, s31, `  (line 21)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vfma.f32, vadd.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_fmamul

`PIECE(sp_fmamul, 4, " vfma.f32 s0, s31, s30\n vmul.f32 s1, s31, s30\n vfma.f32 s2, s31, s30\n vmul.f32 s3, s31, s30\n vfma.f32 s4, s31, s30\n vmul.f32 s5, s31, `  (line 22)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vfma.f32, vmul.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_add_c

`PIECE(sp_add_c, 16, " vadd.f32 s0, s0, s30\n")`  (line 23)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 16 times: vadd.f32 (each waits for the one before). No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_mul_c

`PIECE(sp_mul_c, 16, " vmul.f32 s0, s0, s31\n")`  (line 24)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 16 times: vmul.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_fma_c

`PIECE(sp_fma_c, 16, " vfma.f32 s0, s31, s30\n")`  (line 25)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 16 times: vfma.f32 (through the sum). No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_fma_f

`PIECE(sp_fma_f, 16, " vfma.f32 s0, s1, s28\n vfma.f32 s1, s0, s28\n")`  (line 26)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 16 times: vfma.f32 (through a factor and the sum). No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_mul_add_c

`PIECE(sp_mul_add_c, 16, " vmul.f32 s1, s0, s31\n vadd.f32 s0, s1, s30\n")`  (line 27)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 16 times: vmul.f32, vadd.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_fma3

`PIECE(sp_fma3, 6, " vfma.f32 s0, s31, s30\n vfma.f32 s1, s31, s30\n vfma.f32 s2, s31, s30\n")`  (line 28)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 6 times: vfma.f32 (three sums in turn). No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_fma_alu

`PIECE(sp_fma_alu, 4, " vfma.f32 s0, s31, s30\n adds r3, r3, #1\n vfma.f32 s1, s31, s30\n adds r4, r4, #1\n vfma.f32 s2, s31, s30\n adds r5, r5, #1\n vfma.f32 s3`  (line 29)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vfma.f32, adds. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_add_alu

`PIECE(sp_add_alu, 4, " vadd.f32 s0, s31, s30\n adds r3, r3, #1\n vadd.f32 s1, s31, s30\n adds r4, r4, #1\n vadd.f32 s2, s31, s30\n adds r5, r5, #1\n vadd.f32 s3`  (line 30)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vadd.f32, adds. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_fma_mov

`PIECE(sp_fma_mov, 4, " vfma.f32 s0, s31, s30\n vmov.f32 s8, s31\n vfma.f32 s1, s31, s30\n vmov.f32 s9, s31\n vfma.f32 s2, s31, s30\n vmov.f32 s10, s31\n vfma.f3`  (line 31)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vfma.f32, vmov.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_add_mov

`PIECE(sp_add_mov, 4, " vadd.f32 s0, s31, s30\n vmov.f32 s8, s31\n vadd.f32 s1, s31, s30\n vmov.f32 s9, s31\n vadd.f32 s2, s31, s30\n vmov.f32 s10, s31\n vadd.f3`  (line 32)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vadd.f32, vmov.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_ld

`PIECE(sp_ld, 4, " vldr s0, [r0]\n vldr s1, [r0, #4]\n vldr s2, [r0, #8]\n vldr s3, [r0, #12]\n vldr s4, [r0, #16]\n vldr s5, [r0, #20]\n vldr s6, [r0, #24]\n vl`  (line 33)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vldr. No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_ldd

`PIECE(sp_ldd, 4, " vldr d0, [r0]\n vldr d1, [r0, #8]\n vldr d2, [r0, #16]\n vldr d3, [r0, #24]\n")`  (line 34)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vldr. No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_ldm

`PIECE(sp_ldm, 4, " vldmia r0, {s0-s7}\n")`  (line 35)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vldmia. No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_st

`PIECE(sp_st, 4, " vstr s0, [r0]\n vstr s1, [r0, #4]\n vstr s2, [r0, #8]\n vstr s3, [r0, #12]\n vstr s4, [r0, #16]\n vstr s5, [r0, #20]\n vstr s6, [r0, #24]\n vs`  (line 36)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vstr. No result: only its time counts
- **touches**: the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_ld_fma

`PIECE(sp_ld_fma, 4, " vfma.f32 s0, s31, s30\n vldr s8, [r0]\n vfma.f32 s1, s31, s30\n vldr s9, [r0, #4]\n vfma.f32 s2, s31, s30\n vldr s10, [r0, #8]\n vfma.f32 `  (line 37)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vfma.f32, vldr. No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_ld_add

`PIECE(sp_ld_add, 4, " vadd.f32 s0, s31, s30\n vldr s8, [r0]\n vadd.f32 s1, s31, s30\n vldr s9, [r0, #4]\n vadd.f32 s2, s31, s30\n vldr s10, [r0, #8]\n vadd.f32 `  (line 38)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vadd.f32, vldr. No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_ld_mul

`PIECE(sp_ld_mul, 4, " vmul.f32 s0, s31, s30\n vldr s8, [r0]\n vmul.f32 s1, s31, s30\n vldr s9, [r0, #4]\n vmul.f32 s2, s31, s30\n vldr s10, [r0, #8]\n vmul.f32 `  (line 39)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vmul.f32, vldr. No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_st_fma

`PIECE(sp_st_fma, 4, " vfma.f32 s0, s31, s30\n vstr s8, [r0]\n vfma.f32 s1, s31, s30\n vstr s9, [r0, #4]\n vfma.f32 s2, s31, s30\n vstr s10, [r0, #8]\n vfma.f32 `  (line 40)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vfma.f32, vstr. No result: only its time counts
- **touches**: the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_use_add

`PIECE(sp_use_add, 16, " vldr s0, [r0]\n vadd.f32 s1, s0, s30\n vstr s1, [r0]\n")`  (line 41)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 16 times: vldr, vadd.f32, vstr (load, use, store, round and round). No result: only its time counts
- **touches**: the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_dot1

`PIECE(sp_dot1, 4, " vldr s8, [r0]\n vldr s9, [r1]\n vfma.f32 s0, s8, s9\n vldr s10, [r0, #4]\n vldr s11, [r1, #4]\n vfma.f32 s0, s10, s11\n")`  (line 42)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vldr, vfma.f32 (a sum of products as the compiler writes it). No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_dot_m

`PIECE(sp_dot_m, 4, " vldr s8, [r0]\n vldr s9, [r1]\n vmul.f32 s8, s8, s9\n vadd.f32 s0, s0, s8\n vldr s10, [r0, #4]\n vldr s11, [r1, #4]\n vmul.f32 s10, s10, s1`  (line 43)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vldr, vmul.f32, vadd.f32. No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_dot4

`PIECE(sp_dot4, 4, " vldmia r0, {s8-s11}\n vldmia r1, {s12-s15}\n vfma.f32 s0, s8, s12\n vfma.f32 s1, s9, s13\n vfma.f32 s2, s10, s14\n vfma.f32 s3, s11, s15\n")`  (line 44)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vldmia, vfma.f32 (first all loads, then all sums). No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_dot4m

`PIECE(sp_dot4m, 4, " vldmia r0, {s8-s11}\n vldmia r1, {s12-s15}\n vmul.f32 s8, s8, s12\n vmul.f32 s9, s9, s13\n vmul.f32 s10, s10, s14\n vmul.f32 s11, s11, s15\`  (line 45)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: vldmia, vmul.f32, vadd.f32. No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_div

`PIECE(sp_div, 8, " vdiv.f32 s0, s0, s31\n")`  (line 46)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 8 times: vdiv.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_div_fma

`PIECE(sp_div_fma, 2, " vdiv.f32 s8, s31, s30\n vfma.f32 s0, s31, s30\n vfma.f32 s1, s31, s30\n vfma.f32 s2, s31, s30\n vfma.f32 s3, s31, s30\n vfma.f32 s4, s31,`  (line 47)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 2 times: vdiv.f32, vfma.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_sqrt

`PIECE(sp_sqrt, 8, " vsqrt.f32 s0, s0\n")`  (line 48)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 8 times: vsqrt.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_cmp

`PIECE(sp_cmp, 8, " vcmp.f32 s0, s31\n vmrs APSR_nzcv, fpscr\n it gt\n vmovgt.f32 s1, s2\n")`  (line 49)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 8 times: vcmp.f32, vmrs, it, vmovgt.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_max

`PIECE(sp_max, 8, " vmaxnm.f32 s0, s0, s30\n vminnm.f32 s0, s0, s31\n")`  (line 50)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 8 times: vmaxnm.f32, vminnm.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_cvt

`PIECE(sp_cvt, 8, " vcvt.s32.f32 s1, s0\n vcvt.f32.s32 s2, s1\n")`  (line 51)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 8 times: vcvt.s32.f32, vcvt.f32.s32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_r_s

`PIECE(sp_r_s, 8, " vmov r3, s0\n vmov s1, r3\n")`  (line 52)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 8 times: vmov. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_jump

`PIECE(sp_jump, 8, " cmp r7, #0\n beq 2f\n nop\n2:\n")`  (line 53)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 8 times: cmp, beq, nop (a jump not taken). No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_jump_t

`PIECE(sp_jump_t, 8, " cmp r7, #0\n bne 2f\n nop\n nop\n2:\n")`  (line 54)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 8 times: cmp, bne, nop (taken). No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_jump_x

`PIECE(sp_jump_x, 4, " eor r3, r3, r3, lsl #13\n eor r3, r3, r3, lsr #17\n eor r3, r3, r3, lsl #5\n adds r3, #77\n lsls r4, r3, #15\n bpl 2f\n nop\n2:\n")`  (line 55)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: eor, adds, lsls, bpl, nop (nobody can tell). No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_jump_y

`PIECE(sp_jump_y, 4, " eor r3, r3, r3, lsl #13\n eor r3, r3, r3, lsr #17\n eor r3, r3, r3, lsl #5\n adds r3, #77\n lsls r4, r3, #15\n it mi\n nopmi\n")`  (line 56)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 4 times: eor, adds, lsls, it, nopmi (the same without the jump). No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_far

`PIECE(sp_far, 1, " vldr s0, [r0]\n adds r0, r0, #32\n vadd.f32 s1, s1, s0\n")`  (line 57)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 1 times: vldr, adds, vadd.f32 (a new cache line each time). No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_far2

`PIECE(sp_far2, 1, " vldr s0, [r0]\n vldr s1, [r0, #4]\n vldr s2, [r0, #8]\n vldr s3, [r0, #12]\n vldr s4, [r0, #16]\n vldr s5, [r0, #20]\n vldr s6, [r0, #24]\n `  (line 58)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 1 times: vldr, adds (a whole line). No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_biquad

`PIECE(sp_biquad, 2, " vldr s0, [r0]\n vfma.f32 s1, s0, s30\n vmul.f32 s2, s0, s30\n vmul.f32 s3, s0, s30\n vfms.f32 s2, s1, s30\n vfms.f32 s3, s1, s30\n vstr s1`  (line 59)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 2 times: vldr, vfma.f32, vmul.f32, vfms.f32, vstr, vadd.f32, vmov.f32 (what a line of the SDRAM costs when there is other work to do: 128 sums a line, alone, with a read, with a read asked for a line ahead (PLD), with the line written whole, and with sixteen sums only). No result: only its time counts
- **touches**: the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_work

`PIECE(sp_work, 1, " adds r0, r0, #32\n" WORK_)`  (line 63)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 1 times: adds, vadd.f32. No result: only its time counts
- **touches**: nothing; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_work_r

`PIECE(sp_work_r, 1, " vldr s8, [r0]\n adds r0, r0, #32\n" WORK_)`  (line 64)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 1 times: vldr, adds, vadd.f32. No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_work_p

`PIECE(sp_work_p, 1, " pld [r0, #32]\n vldr s8, [r0]\n adds r0, r0, #32\n" WORK_)`  (line 65)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 1 times: pld, vldr, adds, vadd.f32. No result: only its time counts
- **touches**: nothing; reads the memory at a; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_work_w

`PIECE(sp_work_w, 1, " vstmia r0!, {s8-s15}\n" WORK_)`  (line 66)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 1 times: vstmia, vadd.f32. No result: only its time counts
- **touches**: the memory at a, up to n * 32 bytes; saves and restores every register
- **fails**: never
- calls: nothing of ours

### sp_put

`PIECE(sp_put, 1, " vstmia r0!, {s8-s15}\n vadd.f32 s0, s31, s30\n vadd.f32 s1, s31, s30\n")`  (line 67)

- **needs**: called only by speed_run() from its copy in the code memory; a: 32 floats of 1 or more memory as the piece's place says, b not used, n above 0
- **gives**: the core has done n rounds of 1 times: vstmia, vadd.f32. No result: only its time counts
- **touches**: the memory at a, up to n * 32 bytes; saves and restores every register
- **fails**: never
- calls: nothing of ours

### speed_run

`int speed_run(int k, uint32_t *least, uint32_t *most)`  (line 81)

- **needs**: v_timer(); k 0 to 68, main loop, when the editor asks (0x3007)
- **gives**: how often the piece's loop ran; least and most: cycles for the whole, of five runs
- **touches**: the unused end of our second room in the code memory, the last 4 KB of the library's room in the SDRAM; interrupts are off for 30 us at the most
- **fails**: 0 for a wrong k or when the piece does not fit into the room
- calls: v_lock, v_unlock
- called by: record

## engine/state.c

### keep

`static void keep(void)`  (line 10)

- **needs**: a setting in G.s was changed; main loop
- **gives**: settings_poll() writes the settings about 0.12 s after the last call
- **touches**: G.dirty
- **fails**: never
- calls: nothing of ours
- called by: bright_set, clock_out_set, clock_source_set, drum_bpm_set, drum_follow_set, drum_genre_set, drum_index_set, drum_style_set, drum_vol_set, exp2_foot_set, exp_curve_set, exp_store, foot_mode_set, foot_set and 21 more

### view_get

`GET(view_get, G.s.view)`  (line 15)

- **needs**: nothing
- **gives**: which home view is chosen
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_home, home_event, setup_item

### view_set

`SET(view_set, G.s.view, (uint8_t)v, 0x28)`  (line 15)

- **needs**: v: a home view the screen knows; not checked
- **gives**: the view is v, kept, the editor told
- **touches**: G.s.view
- **fails**: never; only the low 8 bits count
- calls: nothing of ours
- called by: home_event, one_setting, setup_turn

### sleep_get

`GET(sleep_get, G.s.sleep)`  (line 15)

- **needs**: nothing
- **gives**: minutes until the display goes dark, 0 never
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: our_setting, setup_item, setup_turn

### sleep_set

`SET(sleep_set, G.s.sleep, (uint16_t)v, 0)`  (line 15)

- **needs**: v 0 to 65535
- **gives**: that is the time to sleep, kept
- **touches**: G.s.sleep
- **fails**: never
- calls: nothing of ours
- called by: our_setting_put, setup_turn

### mute_moving

`GET(mute_moving, G.s.mute_moving)`  (line 15)

- **needs**: nothing
- **gives**: whether sound is muted while an effect moves
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: move_create, our_setting, setup_item

### mute_moving_set

`SET(mute_moving_set, G.s.mute_moving, (uint8_t)v, 0)`  (line 15)

- **needs**: v 0 or 1
- **gives**: set and kept
- **touches**: G.s.mute_moving
- **fails**: never
- calls: nothing of ours
- called by: our_setting_put, setup_turn

### scheme_get

`int scheme_get(void)`  (line 16)

- **needs**: nothing
- **gives**: the color scheme, 0 to 6
- **touches**: nothing
- **fails**: 0 when the flash holds a number we do not have
- calls: nothing of ours
- called by: frame, our_setting, setup_item, setup_turn

### scheme_set

`void scheme_set(int n)`  (line 16)

- **needs**: main loop
- **gives**: scheme n, limited to 0..6, kept
- **touches**: G.s.ours[2]
- **fails**: never
- calls: keep, lim
- called by: our_setting_put, setup_turn

### tuner_tuning

`int tuner_tuning(void)`  (line 17)

- **needs**: nothing
- **gives**: which tuning the tuner shows, 0 to 31
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_tuner, tuner_event

### tuner_strobe

`int tuner_strobe(void)`  (line 17)

- **needs**: nothing
- **gives**: 1 when the tuner shows the strobe picture
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_tuner, tuner_event

### tuner_tuning_set

`void tuner_tuning_set(int n)`  (line 17)

- **needs**: main loop
- **gives**: tuning n (low 5 bits) set and kept, the picture as before
- **touches**: G.s.ours[1]
- **fails**: never
- calls: keep
- called by: tuner_event

### tuner_strobe_set

`void tuner_strobe_set(int on)`  (line 17)

- **needs**: main loop
- **gives**: the picture chosen and kept, the tuning as before
- **touches**: G.s.ours[1]
- **fails**: never
- calls: keep
- called by: tuner_event

### bright

`GET(bright, G.s.bright)`  (line 18)

- **needs**: nothing
- **gives**: brightness in percent
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: our_setting, setup_item, setup_turn

### bright_set

`void bright_set(int v)`  (line 18)

- **needs**: v_pwm(); main loop
- **gives**: the display is that bright at once, limited to 0..100, kept
- **touches**: G.s.bright, the backlight
- **fails**: never
- calls: keep, lim, v_light
- called by: our_setting_put, setup_turn

### auto_cab

`GET(auto_cab, G.s.auto_cab)`  (line 19)

- **needs**: nothing
- **gives**: 1 when choosing an amplifier brings its cabinet along
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### auto_cab_set

`SET(auto_cab_set, G.s.auto_cab, (uint8_t)v, 0x24)`  (line 19)

- **needs**: v 0 or 1
- **gives**: set, kept, the editor told
- **touches**: G.s.auto_cab
- **fails**: never
- calls: nothing of ours
- called by: one_setting

### input_level

`GET(input_level, G.s.in_level)`  (line 20)

- **needs**: nothing
- **gives**: -20 to 20 dB
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: setup_item, setup_turn

### input_level_set

`SET(input_level_set, G.s.in_level, (int8_t)lim(v, -20, 20), 1)`  (line 20)

- **needs**: main loop
- **gives**: the input's level in dB, limited to -20..20; frame.c uses it from the next block; kept, told
- **touches**: G.s.in_level
- **fails**: never
- calls: nothing of ours
- called by: one_setting, setup_turn

### rec_level

`GET(rec_level, G.s.rec)`  (line 20)

- **needs**: nothing
- **gives**: level of the recording over USB, -20 to 20 dB
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: setup_item, setup_turn

### rec_level_set

`SET(rec_level_set, G.s.rec, (int8_t)lim(v, -20, 20), 5)`  (line 20)

- **needs**: main loop
- **gives**: limited to -20..20 dB, kept, told
- **touches**: G.s.rec
- **fails**: never
- calls: nothing of ours
- called by: one_setting, setup_turn

### mon_level

`GET(mon_level, G.s.mon)`  (line 20)

- **needs**: nothing
- **gives**: level of what the computer plays, -20 to 20 dB
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: setup_item, setup_turn

### mon_level_set

`SET(mon_level_set, G.s.mon, (int8_t)lim(v, -20, 20), 9)`  (line 20)

- **needs**: main loop
- **gives**: limited to -20..20 dB, kept, told
- **touches**: G.s.mon
- **fails**: never
- calls: nothing of ours
- called by: one_setting, setup_turn

### aux_usb

`GET(aux_usb, G.s.aux_usb)`  (line 21)

- **needs**: nothing
- **gives**: 1 when AUX goes into the recording
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: setup_item

### aux_usb_set

`SET(aux_usb_set, G.s.aux_usb, v != 0, 8)`  (line 21)

- **needs**: main loop
- **gives**: any v but 0 is on; kept, told
- **touches**: G.s.aux_usb
- **fails**: never
- calls: nothing of ours
- called by: one_setting, setup_turn

### input_type

`GET(input_type, G.s.in_type)`  (line 21)

- **needs**: nothing
- **gives**: guitar kind 0 to 3
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: setup_item, setup_turn

### input_type_set

`void input_type_set(int v)`  (line 21)

- **needs**: main loop
- **gives**: limited to 0..3; the input's switches follow with the next engine_apply(); kept, told
- **touches**: G.s.in_type, G.todo
- **fails**: never
- calls: go, keep, lim, tell
- called by: one_setting, setup_turn

### no_cab

`int no_cab(int side)`  (line 22)

- **needs**: nothing
- **gives**: 1 when the cabinet is left out on that side (0 left, 1 right)
- **touches**: nothing
- **fails**: 0 for another side
- calls: nothing of ours
- called by: setup_item

### no_cab_set

`void no_cab_set(int side, int on)`  (line 22)

- **needs**: main loop
- **gives**: set for that side, kept, told
- **touches**: G.s.no_cab
- **fails**: another side changes nothing
- calls: keep, tell
- called by: one_setting, setup_turn

### rec_wet

`int rec_wet(int side)`  (line 23)

- **needs**: nothing
- **gives**: 1 when that side of the recording carries the effects
- **touches**: nothing
- **fails**: 0 for another side
- calls: nothing of ours
- called by: setup_item

### rec_wet_set

`void rec_wet_set(int side, int on)`  (line 23)

- **needs**: main loop
- **gives**: set for that side, kept, told
- **touches**: G.s.rec_wet
- **fails**: another side changes nothing
- calls: keep, tell
- called by: one_setting, setup_turn

### usb_legacy

`GET(usb_legacy, G.s.usb_mode)`  (line 24)

- **needs**: nothing
- **gives**: 1 for plain stereo over USB
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: our_setting, setup_item, setup_turn

### usb_legacy_set

`void usb_legacy_set(int v)`  (line 24)

- **needs**: main loop
- **gives**: the pedal leaves the bus and comes back as the other device; kept
- **touches**: G.s.usb_mode, USB
- **fails**: nothing happens when it is so already; the connection to the editor is lost, in legacy for good
- calls: keep, v_usb_mode
- called by: our_setting_put, setup_turn

### bank_direct

`GET(bank_direct, G.s.bank_direct)`  (line 25)

- **needs**: nothing
- **gives**: 1 when bank up and down change the patch at once
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: bank, setup_item

### bank_direct_set

`SET(bank_direct_set, G.s.bank_direct, (uint8_t)v, 0x23)`  (line 25)

- **needs**: v 0 or 1
- **gives**: set, kept, told
- **touches**: G.s.bank_direct
- **fails**: never
- calls: nothing of ours
- called by: one_setting, setup_turn

### foot_mode

`GET(foot_mode, G.s.foot_mode)`  (line 25)

- **needs**: nothing
- **gives**: which of three footswitch layouts is in use
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_feet, feet_event, setup_item, setup_turn

### foot_mode_set

`void foot_mode_set(int v)`  (line 25)

- **needs**: main loop
- **gives**: layout v in use, kept, told
- **touches**: G.s.foot_mode
- **fails**: v outside 0..2 changes nothing
- calls: keep, tell
- called by: feet_event, one_setting, setup_turn

### foot_get

`int foot_get(int mode, int n)`  (line 26)

- **needs**: nothing
- **gives**: the function of place n (press and hold of eight switches, then four pairs) in layout mode
- **touches**: nothing
- **fails**: 0 (none) outside 3 x 20
- calls: nothing of ours
- called by: draw_feet, feet_block, feet_event, foot_function, record

### foot_function

`int foot_function(int n)`  (line 26)

- **needs**: nothing
- **gives**: the same for the layout in use
- **touches**: nothing
- **fails**: 0 outside 0..19
- calls: foot_get
- called by: act_run, edit_event, feet, foot, foot_of, pair

### foot_set

`void foot_set(int mode, int n, int f)`  (line 27)

- **needs**: f a function's number, not checked
- **gives**: the place has function f, kept, told
- **touches**: G.s.foot
- **fails**: a wrong mode or n changes nothing
- calls: keep, tell
- called by: feet_event, record

### exp2_foot_function

`int exp2_foot_function(int n)`  (line 28)

- **needs**: nothing
- **gives**: the function of a switch at the EXP 2 jack
- **touches**: nothing
- **fails**: 0 outside 0..7
- calls: nothing of ours
- called by: bank_event, closes, feet, outside, setup_item, setup_turn

### exp2_foot_set

`void exp2_foot_set(int n, int f)`  (line 28)

- **needs**: f not checked
- **gives**: set, kept, told
- **touches**: G.s.foot2
- **fails**: n outside 0..7 changes nothing
- calls: keep, tell
- called by: one_setting, setup_turn

### exp_curve

`GET(exp_curve, G.s.curve)`  (line 29)

- **needs**: nothing
- **gives**: the treadle's curve: 0 even, 1 slow, 2 fast at the start
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: our_setting, setup_item, setup_turn

### exp_curve_set

`void exp_curve_set(int v)`  (line 29)

- **needs**: main loop
- **gives**: set and kept
- **touches**: G.s.curve
- **fails**: v outside 0..2 changes nothing
- calls: keep
- called by: our_setting_put, setup_turn

### jack_mode

`int jack_mode(int port)`  (line 29)

- **needs**: nothing
- **gives**: what is plugged into EXP 1 (0) or EXP 2 (1): 0 pedal, 1 one switch, 2 two
- **touches**: nothing
- **fails**: 0 for another port
- calls: nothing of ours
- called by: act_event, closes, feet, our_setting, outside, setup_item, setup_turn

### jack_mode_set

`void jack_mode_set(int port, int m)`  (line 30)

- **needs**: m not checked
- **gives**: set, kept, told
- **touches**: G.s.jack
- **fails**: another port changes nothing
- calls: keep, tell
- called by: one_setting, our_setting_put, setup_turn

### midi_source

`GET(midi_source, G.s.midi_src)`  (line 31)

- **needs**: nothing
- **gives**: which MIDI input counts: 0 socket, 1 USB, 2 both
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: midi_rest, setup_item, setup_turn, source_ok

### midi_source_set

`void midi_source_set(int v)`  (line 31)

- **needs**: main loop
- **gives**: set, kept, told
- **touches**: G.s.midi_src
- **fails**: v outside 0..2 changes nothing
- calls: keep, tell
- called by: one_setting, setup_turn

### clock_source

`GET(clock_source, G.s.clk_src)`  (line 31)

- **needs**: nothing
- **gives**: whose clock gives the tempo, 0 to 4 (4: whichever comes)
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: clock_from, setup_item, setup_turn

### clock_source_set

`void clock_source_set(int v)`  (line 31)

- **needs**: main loop
- **gives**: set, kept, told
- **touches**: G.s.clk_src
- **fails**: v outside 0..4 changes nothing
- calls: keep, tell
- called by: one_setting, setup_turn

### clock_out

`GET(clock_out, G.s.clk_out)`  (line 32)

- **needs**: nothing
- **gives**: where our clock goes: bit 0 socket, bit 1 USB
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: clock_tick, one_setting, setup_item, setup_turn

### clock_out_set

`void clock_out_set(int v)`  (line 32)

- **needs**: main loop
- **gives**: set, kept, both bits told
- **touches**: G.s.clk_out
- **fails**: v outside 0..4 changes nothing
- calls: keep, tell
- called by: one_setting, setup_turn

### midi_ch

`int midi_ch(int which)`  (line 33)

- **needs**: nothing
- **gives**: the channel for 0, 1 receiving, 2, 3 sending, socket and USB; 0 all
- **touches**: nothing
- **fails**: 0 for another place
- calls: nothing of ours
- called by: midi_rest, midi_send, setup_item, setup_turn

### midi_ch_set

`void midi_ch_set(int which, int c)`  (line 33)

- **needs**: main loop
- **gives**: limited to 0..16, kept, told
- **touches**: G.s.midi_ch
- **fails**: another place changes nothing
- calls: keep, lim, tell
- called by: one_setting, setup_turn

### midi_msg

`void midi_msg(int n, void *to)`  (line 34)

- **needs**: 3 bytes at to
- **gives**: the three bytes of the user's message n
- **touches**: to
- **fails**: nothing for n outside 0..29 or to 0
- calls: memcpy
- called by: draw_midi, midi_event, msg_send

### midi_msg_set

`void midi_msg_set(int n, const void *from)`  (line 34)

- **needs**: 3 bytes at from
- **gives**: message n set and kept
- **touches**: G.s.msg
- **fails**: nothing for n outside 0..29 or from 0
- calls: keep, memcpy
- called by: midi_event

### tuner_settings

`void tuner_settings(void *to)`  (line 35)

- **needs**: 4 bytes at to
- **gives**: byte 0 the tuner's way of listening, half word 1 the pitch of A in Hz
- **touches**: to
- **fails**: nothing for to 0
- calls: nothing of ours
- called by: tuner_create, tuner_event, tuner_run

### tuner_mode_set

`SET(tuner_mode_set, G.s.tuner_mode, (uint8_t)v, 0)`  (line 35)

- **needs**: v 0 mute, 1 bypass, 2 through; not checked
- **gives**: set and kept
- **touches**: G.s.tuner_mode
- **fails**: never
- calls: nothing of ours
- called by: t_mode, tuner_create

### tuner_ref_set

`SET(tuner_ref_set, G.s.ref, (uint16_t)v, 0)`  (line 35)

- **needs**: v in Hz; screen and editor keep it within 415 to 475, not checked here
- **gives**: set and kept
- **touches**: G.s.ref
- **fails**: never
- calls: nothing of ours
- called by: our_setting_put, t_ref

### master_get

`float master_get(void)`  (line 36)

- **needs**: nothing
- **gives**: where the volume knob stands, 0 to 1
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: one_setting, record, reset_event, settings_block

### master_set

`void master_set(float v)`  (line 36)

- **needs**: callable from the main loop; the audio interrupt reads it
- **gives**: the volume, limited to 1, silent below 0.005
- **touches**: one float at 0x2025fe5c
- **fails**: never
- calls: nothing of ours
- called by: act_event, boot_run, reset_event, reset_run, start_exit, to_updater

### tuner_fft_read

`int tuner_fft_read(void *to)`  (line 37)

- **needs**: 8 bytes at to
- **gives**: 0; note, octave, sharp and the frequency the tuner hears now
- **touches**: to
- **fails**: -1 when it hears none; to then holds the last
- calls: nothing of ours
- called by: tuner_run

### tuner_on

`void tuner_on(int on)`  (line 37)

- **needs**: nothing
- **gives**: the tuner listens or not from the next block
- **touches**: one byte at 0x2025e198
- **fails**: never
- calls: nothing of ours
- called by: tuner_create, tuner_exit

### engine_get

`GET(engine_get, G.engine)`  (line 38)

- **needs**: nothing
- **gives**: 0 silent, 1 without effects, 2 with
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: move_create, tuner_create

### engine_set

`void engine_set(int m)`  (line 38)

- **needs**: main loop
- **gives**: mode m with the next engine_apply(), faded
- **touches**: G.engine, G.todo
- **fails**: m outside 0..2 changes nothing
- calls: go
- called by: check_create, check_exit, move_create, move_exit, start_exit, t_mode, tuner_create, tuner_exit

### eq_kind

`static int eq_kind(int k)`  (line 43)

- **needs**: k 0 to 30
- **gives**: what value k of the global EQ is: 0 a switch, 1 Hz, 2 Q, 3 dB, 4 the level at the end
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: geq_max, geq_min, geq_step, geq_text

### geq_on

`GET(geq_on, G.s.geq_on)`  (line 44)

- **needs**: nothing
- **gives**: 1 when the global EQ is on
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_geq, geq_event, setup_item

### geq_on_set

`void geq_on_set(int on)`  (line 44)

- **needs**: main loop
- **gives**: on or off from the next block, kept, told
- **touches**: G.s.geq_on
- **fails**: nothing happens when it is so already
- calls: keep, tell
- called by: geq_event, one_setting, setup_turn

### geq_get

`float geq_get(int k)`  (line 45)

- **needs**: nothing
- **gives**: value k
- **touches**: nothing
- **fails**: 0 outside 0..31
- calls: nothing of ours
- called by: draw_geq, geq_event, geq_turns, setup_item

### geq_min

`float geq_min(int k)`  (line 45)

- **needs**: nothing
- **gives**: the least value k may have; 19 Hz for the low cut means off
- **touches**: nothing
- **fails**: 0 from 30 on
- calls: eq_kind
- called by: geq_put

### geq_max

`float geq_max(int k)`  (line 45)

- **needs**: nothing
- **gives**: the most value k may have; 20001 Hz for the high cut means off
- **touches**: nothing
- **fails**: 0 from 31 on
- calls: eq_kind
- called by: geq_put

### geq_step

`void geq_step(int k, int n)`  (line 46)

- **needs**: main loop
- **gives**: value k moved by n steps of its own size; the two high frequencies turn the other way
- **touches**: as geq_put()
- **fails**: k outside 0..30 changes nothing
- calls: eq_kind, geq_put
- called by: geq_event, setup_turn

### geq_put

`void geq_put(int k, float v)`  (line 50)

- **needs**: main loop
- **gives**: value k is v, limited to its range, kept, told; the sound follows with the next block
- **touches**: G.s.geq
- **fails**: k outside 0..30 or a v that is no number changes nothing
- calls: editor_tell, geq_max, geq_min, keep, limf
- called by: geq_step, record

### geq_text

`int geq_text(int k, char *to, int len)`  (line 53)

- **needs**: len letters at to
- **gives**: 0 and the value as the screen shows it, with its unit, OFF at the ends of the cuts
- **touches**: to
- **fails**: -1 outside 0..30
- calls: copy, eq_kind, in_units
- called by: draw_geq

### loop_tempo

`static void loop_tempo(int bpm)`  (line 59)

- **needs**: bpm above 0
- **gives**: looper and drums know the tempo and the length of a beat, counted anew
- **touches**: LOOP_CTL +0x39 to +0x3f
- **fails**: divides by zero for 0: callers keep 20 to 400
- calls: nothing of ours
- called by: drum_tempo, settings_apply

### loop_flag

`static void loop_flag(int bit, int on)`  (line 60)

- **needs**: bit 1 (in step with the beat) or 2 (drums run)
- **gives**: the bit is set or not, the beat counted anew
- **touches**: LOOP_CTL +0x38, +0x39
- **fails**: never; the audio interrupt may read between the two bytes, which does no harm
- calls: nothing of ours
- called by: drum_on_set, loop_sync_set, settings_apply

### drum_tempo

`static void drum_tempo(void)`  (line 61)

- **needs**: main loop
- **gives**: drums and looper play at G.s.drum_bpm, the editor told
- **touches**: the control bytes; a tempo below 20 becomes 120
- **fails**: never
- calls: loop_tempo, tell
- called by: drum_bpm_set, drum_follow_set, patch_select, tempo_set

### drum_pick

`static void drum_pick(int g, int s)`  (line 62)

- **needs**: main loop
- **gives**: genre g and style s, limited to what there is, play from the next beat
- **touches**: G.s.genre, G.s.style, DRUM_CTL
- **fails**: never
- calls: lim
- called by: drum_genre_set, drum_index_set, drum_style_set, settings_apply

### drum_on

`GET(drum_on, G.drum_on)`  (line 63)

- **needs**: nothing
- **gives**: 1 while the drums play
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: act, act_event, draw_drums, draw_loop, foot, loop_event, loop_lamps, tick

### drum_get

`void drum_get(void *to)`  (line 63)

- **needs**: 8 bytes at to
- **gives**: genre, style, tempo, follow and volume as they lie in the settings
- **touches**: to
- **fails**: nothing for to 0
- calls: memcpy
- called by: draw_drums, drum_tempo_now, drums_event

### drum_genre

`const char *drum_genre(int g)`  (line 63)

- **needs**: nothing
- **gives**: the name of genre g
- **touches**: nothing
- **fails**: the nearest one for a wrong g
- calls: lim
- called by: draw_drums

### drum_style

`const char *drum_style(int g, int s)`  (line 63)

- **needs**: nothing
- **gives**: the name of style s of genre g
- **touches**: nothing
- **fails**: the nearest for wrong numbers
- calls: lim
- called by: draw_drums

### drum_styles

`int drum_styles(int g)`  (line 63)

- **needs**: nothing
- **gives**: how many styles genre g has
- **touches**: nothing
- **fails**: 0 outside 0..7
- calls: nothing of ours
- called by: draw_drums, drums_event

### drum_genre_set

`void drum_genre_set(int g)`  (line 64)

- **needs**: main loop
- **gives**: genre g with its first style, kept, told
- **touches**: see drum_pick()
- **fails**: limited to what there is
- calls: drum_pick, keep, tell
- called by: drums_event

### drum_style_set

`void drum_style_set(int s)`  (line 64)

- **needs**: main loop
- **gives**: style s of the genre in use, kept, told
- **touches**: see drum_pick()
- **fails**: limited to what there is
- calls: drum_pick, keep, tell
- called by: drums_event

### drum_index_set

`void drum_index_set(int n)`  (line 65)

- **needs**: main loop
- **gives**: pattern n of all 100, kept, told
- **touches**: see drum_pick()
- **fails**: n outside 0..99 changes nothing
- calls: drum_pick, keep, tell
- called by: act, control, record

### drum_index

`int drum_index(void)`  (line 65)

- **needs**: nothing
- **gives**: the pattern in use, 0 to 99
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: act, drums_block, record

### drum_on_set

`void drum_on_set(int on)`  (line 66)

- **needs**: main loop
- **gives**: the drums start or stop; the looper's beat goes with them; told
- **touches**: G.drum_on, control bytes
- **fails**: nothing happens when it is so already
- calls: loop_flag, tell
- called by: act, act_event, control, drums_go, loop_event, record

### drum_vol_set

`void drum_vol_set(int v)`  (line 67)

- **needs**: main loop
- **gives**: volume v, kept, told
- **touches**: G.s.drum_vol, DRUM_CTL
- **fails**: v outside 0..100 changes nothing
- calls: keep, tell
- called by: control, drums_event, record

### patch_tempo_tell

`static void patch_tempo_tell(void)`  (line 68)

- **needs**: nothing
- **gives**: the editor knows the patch's tempo
- **touches**: the editor's queue
- **fails**: see tell()
- calls: tell
- called by: drum_bpm_set, tempo_set

### drum_bpm_set

`void drum_bpm_set(int bpm)`  (line 69)

- **needs**: main loop
- **gives**: tempo of the drums, limited to 20..400, kept; the patch's too when they go together
- **touches**: G.s, G.p.bpm, control bytes
- **fails**: nothing happens while they go together and a clock from outside rules
- calls: drum_tempo, keep, lim, patch_tempo_tell, patch_touch
- called by: drums_event, record

### drum_follow_set

`void drum_follow_set(int on)`  (line 70)

- **needs**: main loop
- **gives**: drums and patch share a tempo, or not; kept
- **touches**: G.s.follow, G.s.drum_bpm
- **fails**: never
- calls: drum_tempo, keep
- called by: drums_event, our_setting_put

### loop_get

`void loop_get(void *to)`  (line 71)

- **needs**: 6 bytes at to
- **gives**: volumes of recording and playing, place, whether one long mono loop, in step, starts by itself
- **touches**: to
- **fails**: nothing for to 0
- calls: memcpy
- called by: draw_loop, loop_event, loop_item

### loop_auto_set

`SET(loop_auto_set, G.s.autorec, (uint8_t)v, 0)`  (line 71)

- **needs**: v 0 or 1
- **gives**: recording starts with the first note; kept
- **touches**: G.s.autorec
- **fails**: never
- calls: nothing of ours
- called by: control, loop_event

### loop_rec_vol

`void loop_rec_vol(int v)`  (line 72)

- **needs**: main loop
- **gives**: volume of what is recorded, kept
- **touches**: G.s.rec_vol, LOOP_CTL
- **fails**: v outside 0..100 changes nothing
- calls: keep
- called by: control, loop_event

### loop_play_vol

`void loop_play_vol(int v)`  (line 72)

- **needs**: main loop
- **gives**: volume of what is played, kept
- **touches**: G.s.play_vol, LOOP_CTL
- **fails**: v outside 0..100 changes nothing
- calls: keep
- called by: control, loop_event

### loop_place

`static void loop_place(int post)`  (line 73)

- **needs**: nothing
- **gives**: the looper sits before (0) or behind the effects from the next block
- **touches**: LOOP_CTL +4, +5
- **fails**: never
- calls: nothing of ours
- called by: draw_move, item, loop_place_set, settings_apply

### loop_place_set

`void loop_place_set(int post)`  (line 73)

- **needs**: main loop
- **gives**: the same, kept
- **touches**: G.s.post, LOOP_CTL
- **fails**: never
- calls: keep, loop_place
- called by: control, loop_event

### loop_long

`static void loop_long(int stereo)`  (line 74)

- **needs**: nothing
- **gives**: when stereo differs from what the looper has, it is asked to change over
- **touches**: LOOP_CTL +0x48
- **fails**: the looper drops its recording when it does
- calls: nothing of ours
- called by: loop_long_set, settings_apply

### loop_long_set

`void loop_long_set(int on)`  (line 74)

- **needs**: main loop
- **gives**: on: one long mono loop; off: stereo, half as long; kept
- **touches**: G.s.stereo, LOOP_CTL
- **fails**: the recording is lost by the change
- calls: keep, loop_long
- called by: loop_event

### loop_sync_set

`void loop_sync_set(int on)`  (line 74)

- **needs**: main loop
- **gives**: loops close on the beat, or not; kept
- **touches**: G.s.sync, LOOP_CTL
- **fails**: never
- calls: keep, loop_flag
- called by: loop_event

### loop_armed

`GET(loop_armed, R8(LOOP_CTL, 0xf4) != 0)`  (line 75)

- **needs**: nothing
- **gives**: 1 while recording waits for the first note
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: control, draw_loop, loop_event, loop_lamps

### loop_state

`GET(loop_state, R8(LOOP_CTL, 1))`  (line 75)

- **needs**: nothing
- **gives**: what the looper does: 0 empty, 1 stopped, 3 playing, 4 recording, 5 recording over it
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: control, draw_loop, loop_event, loop_lamps

### loop_half

`GET(loop_half, (int8_t)R8(LOOP_CTL, 6))`  (line 75)

- **needs**: nothing
- **gives**: 1 at half speed
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_loop, loop_event

### loop_back

`GET(loop_back, R8(LOOP_CTL, 7) != 0)`  (line 75)

- **needs**: nothing
- **gives**: 1 when it plays backwards
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_loop, loop_event

### loop_do

`void loop_do(int c)`  (line 75)

- **needs**: c 0 clear, 1 stop, 3 play (also ends a recording), 4 record, 5 record over it
- **gives**: the looper does it with the next block, where its state allows it
- **touches**: LOOP_CTL +0
- **fails**: a second command within one block takes the place of the first
- calls: nothing of ours
- called by: control, loop_event

### loop_arm

`void loop_arm(int on)`  (line 76)

- **needs**: main loop
- **gives**: recording waits for the first note, or no longer
- **touches**: LOOP_CTL +0xf4, +0xf8; interrupts off for a moment
- **fails**: never
- calls: v_lock, v_unlock
- called by: control, loop_event

### loop_half_set

`void loop_half_set(int on)`  (line 76)

- **needs**: nothing
- **gives**: half speed or not from the next block
- **touches**: LOOP_CTL +6
- **fails**: on above 1 changes nothing
- calls: nothing of ours
- called by: control, loop_event

### loop_back_set

`void loop_back_set(int on)`  (line 76)

- **needs**: nothing
- **gives**: backwards or not from the next block
- **touches**: LOOP_CTL +7
- **fails**: never
- calls: nothing of ours
- called by: control, loop_event

### loop_time

`static int loop_time(int n)`  (line 77)

- **needs**: n in samples as the looper counts
- **gives**: milliseconds, with its lanes taken into account
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: loop_length, loop_ms

### loop_length

`int loop_length(void)`  (line 78)

- **needs**: nothing
- **gives**: length of the loop in ms
- **touches**: nothing
- **fails**: 0 when there is none
- calls: loop_time
- called by: draw_loop

### loop_ms

`int loop_ms(void)`  (line 78)

- **needs**: nothing
- **gives**: where it plays or records now, in ms; counted down when it goes backwards
- **touches**: nothing
- **fails**: never
- calls: loop_time
- called by: draw_loop

### vol_get

`GET(vol_get, G.p.vol)`  (line 81)

- **needs**: nothing
- **gives**: the patch's volume, 0 to 100
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: control, item, item_quick, turn, turn_quick

### vol_set

`void vol_set(int v)`  (line 81)

- **needs**: main loop
- **gives**: volume v, told, the patch marked as changed; the scenes learn of it
- **touches**: G.p.vol, scenes
- **fails**: v outside 0..100 changes nothing
- calls: patch_touch, scene_all, scene_turned, tell
- called by: control, patch_setting, turn, turn_quick

### pan_get

`GET(pan_get, G.p.pan)`  (line 81)

- **needs**: nothing
- **gives**: balance, -100 left to 100 right
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: item, turn

### pan_set

`void pan_set(int v)`  (line 81)

- **needs**: main loop
- **gives**: balance v, told, patch changed
- **touches**: G.p.pan
- **fails**: outside -100..100 changes nothing
- calls: patch_touch, tell
- called by: patch_setting, turn

### tempo_get

`GET(tempo_get, G.p.bpm)`  (line 82)

- **needs**: nothing
- **gives**: the patch's tempo in beats a minute
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: act_run, clock_tick, control, draw_loop, head_right, item, item_quick, loop_lamps, tempo_now, turn, turn_quick

### tempo_set

`void tempo_set(int bpm, int from_midi)`  (line 82)

- **needs**: main loop; from_midi 1 when a clock from outside says so
- **gives**: when the clock's source allows it: the tempo, limited to 20..400, for echoes and, if they go together, the drums; the editor is told in any case
- **touches**: G.p.bpm, G.s.drum_bpm
- **fails**: refused when another source rules: the editor's figure is put right
- calls: drum_tempo, keep, lim, patch_tempo_tell, patch_touch
- called by: control, patch_setting, tap, tempo_put, turn, turn_quick

### tap

`void tap(void)`  (line 86)

- **needs**: the main loop, at each tap
- **gives**: from the second tap on that agrees with the ones before (within a fifth), the tempo is their middle over the last four, 40 to 250
- **touches**: its memory of taps, tempo_set()
- **fails**: a gap under 0.2 or over 2 seconds begins anew
- calls: lim, millis, tempo_set
- called by: act, control, doubler, get, play, proc, read, shift, speak, taps, voice#4

### slot_on

`int slot_on(int s)`  (line 91)

- **needs**: nothing
- **gives**: 1 when block s is on
- **touches**: nothing
- **fails**: 0 for a wrong s
- calls: nothing of ours
- called by: act_event, act_run, ctrl_lit, draw_edit, draw_home, draw_list, draw_move, draw_over, edit_event, home_event, item_quick, move_event, path_late, record and 1 more

### slots_heard

`static void slots_heard(uint32_t which)`  (line 93)

- **needs**: G.p.on is as it shall be; which: the blocks that changed
- **gives**: the audio side fades them over, lamps and rings follow, the editor is told of each
- **touches**: G.on, the lamps
- **fails**: while a patch loads G.on waits
- calls: rings, slot_on, tell
- called by: ctrl_press, exp1_page_set, scene_set, slot_set

### linked

`static int linked(void)`  (line 96)

- **needs**: a patch is loaded
- **gives**: 1 when page A moves the volume and page B the wah: then exactly one of the two is on
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: allowed, ctrl_lit, ctrl_press, exp1_page_set, patch_select, scene_set, slot_set

### allowed

`static int allowed(int page)`  (line 97)

- **needs**: page 0 or 1
- **gives**: the page that may be used: 0 when the wah's block is empty and the two are linked
- **touches**: nothing
- **fails**: never
- calls: linked, slot_none
- called by: ctrl_press, exp1_page_set, patch_select, slot_set, wah_gone

### wah_gone

`void wah_gone(void)`  (line 98)

- **needs**: the wah's block was just emptied
- **gives**: the treadle is back on the volume's page
- **touches**: see exp1_page_set()
- **fails**: nothing when it was there already
- calls: allowed, exp1_page_set
- called by: fx_select

### paired

`static uint32_t paired(uint32_t on, int page)`  (line 99)

- **needs**: on: all switches as bits
- **gives**: the same with only volume (page 0) or only wah (page 1) on
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: ctrl_press, exp1_page_set, patch_select, slot_set

### slot_set

`void slot_set(int s, int on)`  (line 100)

- **needs**: main loop
- **gives**: block s on or off, faded, told, patch changed; volume and wah, when linked, change the page instead
- **touches**: G.p.on, G.p.page
- **fails**: a wrong s changes nothing
- calls: allowed, exp1_page_set, linked, paired, patch_touch, slots_heard
- called by: act_event, act_run, control, edit_event, exp1_page_set, home_event, move_event, record

### ctrl_on

`int ctrl_on(int c)`  (line 102)

- **needs**: nothing
- **gives**: whether CTRL c was pressed on
- **touches**: nothing
- **fails**: 0 outside 0..7
- calls: nothing of ours
- called by: empty_switch

### ctrl_has

`int ctrl_has(int c, int s)`  (line 102)

- **needs**: nothing
- **gives**: 1 when CTRL c switches block s
- **touches**: nothing
- **fails**: 0 for wrong numbers
- calls: nothing of ours
- called by: ctrl_lit, draw_edit, empty_switch, foot, item

### ctrl_lit

`int ctrl_lit(int c)`  (line 104)

- **needs**: main loop
- **gives**: what the lamp and the name of CTRL c show, from its blocks as they are now: 0 all off, 1 and up: 1 + the first one that is on
- **touches**: nothing
- **fails**: -1 with no effect behind it or c outside 0..7; wah and volume linked and both behind it: only the wah counts
- calls: ctrl_has, linked, slot_none, slot_on
- called by: act_run, foot

### ctrl_tell

`void ctrl_tell(int c)`  (line 105)

- **needs**: c 0 to 7
- **gives**: the editor knows its state and its blocks
- **touches**: the editor's queue
- **fails**: see editor_tell()
- calls: editor_tell
- called by: ctrl_has_set, ctrl_press, record, scene_set

### ctrl_press

`void ctrl_press(int c)`  (line 106)

- **needs**: main loop
- **gives**: every block of CTRL c changes over, linked wah and volume keep their rule, told, patch changed
- **touches**: G.p.on, G.p.ctrl_on, G.p.page
- **fails**: c outside 0..7 changes nothing
- calls: allowed, ctrl_tell, exp1_page_set, linked, paired, patch_touch, slots_heard
- called by: act, control

### ctrl_has_set

`void ctrl_has_set(int c, int s, int on)`  (line 108)

- **needs**: main loop
- **gives**: CTRL c switches block s, or not; told, patch changed
- **touches**: G.p.ctrl
- **fails**: wrong numbers change nothing
- calls: ctrl_tell, patch_touch
- called by: turn

### order_tell

`void order_tell(void)`  (line 109)

- **needs**: a patch is loaded
- **gives**: the editor knows order and loop places
- **touches**: the editor's queue
- **fails**: see editor_tell()
- calls: editor_tell, memcpy
- called by: chain_move, loop_pos_set, record

### chain_at

`int chain_at(int i)`  (line 110)

- **needs**: nothing
- **gives**: which block is at place i of the chain
- **touches**: nothing
- **fails**: 0 outside 0..10
- calls: nothing of ours
- called by: act_event, draw_edit, draw_home, draw_move, edit_create, find, follow, go, loop_place

### chain_move

`void chain_move(int from, int to)`  (line 111)

- **needs**: main loop
- **gives**: the block at from stands at to, those between move up; the sound follows with the next engine_apply(); told, patch changed
- **touches**: G.p.order, G.todo
- **fails**: wrong places change nothing
- calls: go, order_tell, patch_touch
- called by: move_event

### loop_pos

`int loop_pos(int w)`  (line 112)

- **needs**: nothing
- **gives**: where the effects loop leaves (0) and comes back (1)
- **touches**: nothing
- **fails**: 0 for another w
- calls: nothing of ours
- called by: draw_move, item, loop_show, loop_turn

### loop_pos_set

`void loop_pos_set(int w, int p)`  (line 113)

- **needs**: main loop
- **gives**: moved, never past the other end; told, patch changed
- **touches**: G.p.loop_pos, G.todo
- **fails**: nothing when it does not move
- calls: go, lim, order_tell, patch_touch
- called by: loop_turn

### loop_level

`int loop_level(int w)`  (line 114)

- **needs**: nothing
- **gives**: level of send (0) or return (1), 0 to 100
- **touches**: nothing
- **fails**: 0 for another w
- calls: nothing of ours
- called by: item, turn

### loop_level_set

`void loop_level_set(int w, int v)`  (line 114)

- **needs**: main loop
- **gives**: limited to 0..100, heard at once, told, patch changed
- **touches**: G.p.loop_level, G.loop_level
- **fails**: nothing when it does not change
- calls: lim, patch_touch, tell
- called by: patch_setting, turn

### loop_mode

`GET(loop_mode, G.p.loop_mode)`  (line 115)

- **needs**: nothing
- **gives**: 0 beside the chain, 1 within it; 2 more: off
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_move, loop_mode_turn, loop_show, loop_word, path_late

### loop_mode_set

`void loop_mode_set(int m)`  (line 115)

- **needs**: main loop
- **gives**: set, heard at once, told, patch changed
- **touches**: G.p.loop_mode, G.loop_mode
- **fails**: outside 0..3 changes nothing
- calls: patch_touch, tell
- called by: loop_mode_turn, loop_switch, patch_setting

### loop_is_on

`int loop_is_on(void)`  (line 116)

- **needs**: nothing
- **gives**: 1 when the effects loop is on
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: act_run, foot

### loop_switch

`void loop_switch(void)`  (line 116)

- **needs**: main loop
- **gives**: on or off, its kind kept
- **touches**: see loop_mode_set()
- **fails**: never
- calls: loop_mode_set
- called by: act

### quick_slot

`int quick_slot(int n)`  (line 117)

- **needs**: nothing
- **gives**: the block quick knob n turns; 11 the volume, 12 the tempo
- **touches**: nothing
- **fails**: 0 outside 0..2
- calls: nothing of ours
- called by: control, item, item_quick, turn, turn_quick

### quick_knob

`int quick_knob(int n)`  (line 117)

- **needs**: nothing
- **gives**: the knob of it
- **touches**: nothing
- **fails**: 0 outside 0..2
- calls: nothing of ours
- called by: control, item, item_quick, turn, turn_quick

### quick_set

`void quick_set(int n, int s, int k)`  (line 117)

- **needs**: s, k not checked
- **gives**: quick knob n turns that; told, patch changed
- **touches**: G.p.quick_*
- **fails**: n outside 0..2 changes nothing
- calls: patch_touch, quick_tell
- called by: record, turn

### foot

`static foot_t *foot(int page, int n)`  (line 120)

- **needs**: nothing
- **gives**: place n of page A, B or the jack's (2)
- **touches**: nothing
- **fails**: 0 for wrong numbers
- calls: nothing of ours
- called by: bound, exp1_page_set, exp_knob, exp_max, exp_max_turn, exp_min, exp_min_turn, exp_page_apply, exp_set, exp_slot, feet, scene_set

### exp_slot

`int exp_slot(int p, int n)`  (line 121)

- **needs**: nothing
- **gives**: the block it moves, -1 none
- **touches**: nothing
- **fails**: 0 for wrong numbers
- calls: foot
- called by: item, outside, turn

### exp_knob

`int exp_knob(int p, int n)`  (line 121)

- **needs**: nothing
- **gives**: the knob it moves, -1 none
- **touches**: nothing
- **fails**: 0 for wrong numbers
- calls: foot
- called by: item, outside, turn

### exp_min

`float exp_min(int p, int n)`  (line 121)

- **needs**: nothing
- **gives**: the knob's value at the heel
- **touches**: nothing
- **fails**: 0 for wrong numbers
- calls: foot
- called by: item

### exp_max

`float exp_max(int p, int n)`  (line 121)

- **needs**: nothing
- **gives**: the knob's value at the toe
- **touches**: nothing
- **fails**: 0 for wrong numbers
- calls: foot
- called by: item

### bound

`static void bound(int p, int n, float v, int hi)`  (line 122)

- **needs**: main loop; hi 0 heel, 1 toe
- **gives**: the end is v, limited to the knob's range, for every place of the page that moves the same knob; told, patch changed
- **touches**: G.p.foot
- **fails**: nothing when the place moves nothing
- calls: exp_tell, foot, knob_max, knob_min, limf, patch_touch
- called by: exp_max_set, exp_max_turn, exp_min_set, exp_min_turn

### exp_min_set

`void exp_min_set(float v, int p, int n)`  (line 126)

- **needs**: main loop
- **gives**: see bound() for the heel
- **touches**: G.p.foot
- **fails**: as bound()
- calls: bound
- called by: record

### exp_max_set

`void exp_max_set(float v, int p, int n)`  (line 126)

- **needs**: main loop
- **gives**: see bound() for the toe
- **touches**: G.p.foot
- **fails**: as bound()
- calls: bound
- called by: record

### exp_min_turn

`void exp_min_turn(int p, int n, int d)`  (line 127)

- **needs**: main loop
- **gives**: the heel's value moved by d clicks as the knob itself would move
- **touches**: G.p.foot
- **fails**: as bound()
- calls: bound, foot, knob_far
- called by: turn

### exp_max_turn

`void exp_max_turn(int p, int n, int d)`  (line 127)

- **needs**: main loop
- **gives**: the toe's value moved by d clicks
- **touches**: G.p.foot
- **fails**: as bound()
- calls: bound, foot, knob_far
- called by: turn

### exp_set

`void exp_set(int p, int n, int s, int k)`  (line 128)

- **needs**: main loop
- **gives**: place n moves knob k of block s, over its whole range or the range another place of the page has for it; s or k below 0: nothing; told, patch changed
- **touches**: G.p.foot
- **fails**: wrong numbers, or the same as before, change nothing
- calls: exp_tell, foot, knob_max, knob_min, patch_touch
- called by: record, turn

### exp1_page

`GET(exp1_page, G.p.page)`  (line 133)

- **needs**: nothing
- **gives**: the page the built-in treadle uses, 0 A or 1 B
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: act, act_run, control, foot

### exp1_page_set

`void exp1_page_set(int page)`  (line 134)

- **needs**: main loop
- **gives**: page in use, wah and volume go on and off with it, told; the treadle's place counts for the new page at once
- **touches**: G.p.page, G.p.on, the knobs it moves
- **fails**: nothing for the same or a wrong page, or when page B has no wah to move
- calls: allowed, exp_page_apply, foot, linked, paired, patch_touch, slot_set, slots_heard, tell
- called by: act, control, ctrl_press, exp_apply, slot_set, wah_gone

### exp_page_apply

`void exp_page_apply(float x, int page)`  (line 140)

- **needs**: x 0 to 1
- **gives**: every knob of that page stands where x puts it between heel and toe
- **touches**: the knobs in G.p and G.knob
- **fails**: places that move nothing are left out; a wrong page moves nothing
- calls: foot, knob_put
- called by: control, exp1_page_set, exp_to, patch_select

### exp_place

`float exp_place(int pedal, int v)`  (line 141)

- **needs**: v 0 to 255 as v_adc() gives
- **gives**: how far the pedal is down, 0 to 1, the treadle's own angle taken out
- **touches**: nothing
- **fails**: 0 for another pedal or one that is not calibrated
- calls: lim
- called by: exp_to, midi_event

### exp_start

`void exp_start(void)`  (line 146)

- **needs**: panel_start(), a patch loaded; once at start
- **gives**: knobs stand where the pedals are; a foot already on the toe switch does not change the page
- **touches**: G.strong, G.pedal, the knobs
- **fails**: never
- calls: exp_to, v_adc
- called by: start_exit

### exp_apply

`void exp_apply(int pedal, int v)`  (line 149)

- **needs**: main loop, when a pedal moved
- **gives**: its knobs follow; pressing the treadle beyond the toe changes the page once until it comes back
- **touches**: G.strong, G.pedal, G.p.page, the knobs
- **fails**: another pedal than 0 or 1 is not heard
- calls: exp1_page_set, exp_to
- called by: act_event, midi_exit

### exp_to

`static void exp_to(int pedal, int v, int page)`  (line 154)

- **needs**: pedal 0 or 1
- **gives**: the pedal's place, through the chosen curve, is in G.pedal and on the page's knobs
- **touches**: G.pedal, the knobs
- **fails**: never
- calls: dsp_exp2, dsp_log2, exp_page_apply, exp_place
- called by: exp_apply, exp_start

### exp_store

`int exp_store(int pedal, int heel, int toe, int strong)`  (line 158)

- **needs**: measured values of heel, toe and hard press, 0 to 255
- **gives**: 0; kept, a little inside what was measured
- **touches**: G.s.heel, toe, strong
- **fails**: -1 and nothing kept when they lie too close together (50 between heel and toe, 10 to the press)
- calls: keep
- called by: cal_event

### old_layout

`static void old_layout(patch_t *p)`  (line 164)

- **needs**: a patch of ours or of any firmware since V1.0 at p, magic checked
- **gives**: it is in today's layout
- **touches**: the patch at p
- **fails**: nothing for version 3; a version nobody made is read as version 1
- calls: memcpy, memset
- called by: patch_load, reset_step

### patch_empty

`void patch_empty(patch_t *p)`  (line 169)

- **needs**: room at p
- **gives**: a bare patch: the first effect of each kind, amplifier and cabinet on, volume 50, 120 beats
- **touches**: the patch at p
- **fails**: never
- calls: cab_knob, copy, fx_id, knob_place, knob_start, memset
- called by: patch_from, patch_load, record

### patch_load

`int patch_load(int n, void *to)`  (line 175)

- **needs**: stores_open(); 976 bytes at to
- **gives**: 0; patch n as stored, else the factory's, else a bare one, in today's layout, its tempo within bounds
- **touches**: the memory at to
- **fails**: -1 for n outside 0..255
- calls: flash_read, log_read, old_layout, patch_empty
- called by: patch_select, record

### patch_name_of

`int patch_name_of(int n, char *to, int len)`  (line 181)

- **needs**: len letters at to
- **gives**: the name of patch n, read from the flash; 0
- **touches**: to
- **fails**: "Empty" when there is none
- calls: copy, flash_read, log_read
- called by: bank_read, draw_home, draw_save, record

### patch_now

`GET(patch_now, G.s.patch)`  (line 185)

- **needs**: nothing
- **gives**: the patch in use, 0 to 255
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: act, act_event, act_run, bank, bank_create, bank_event, control, cpu_max_step, draw_bank, draw_edit, draw_home, draw_loop, draw_save, empty_switch and 5 more

### patch_changed

`GET(patch_changed, G.changed)`  (line 185)

- **needs**: nothing
- **gives**: 1 when it differs from what is stored
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_home, home_run

### patch_name

`const char *patch_name(void)`  (line 185)

- **needs**: nothing
- **gives**: the name of the patch in use
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: act_event, name_start, patch_title

### patch_select

`void patch_select(int n)`  (line 186)

- **needs**: main loop
- **gives**: patch n is in use: told, scenes opened, its effects load with the next engine_apply() while the sound is faded, tempo and pedals follow, not marked as changed, kept as the last one; a block whose effect we do not have gets the first of its list (None, or the first cabinet) and keeps its number; no block counts as chosen last
- **touches**: G.p, G.now, G.s.patch, scenes, G.todo, e_last
- **fails**: n outside 0..255 changes nothing; changes that were not saved are gone
- calls: allowed, cab_of, drum_tempo, exp_page_apply, fx_find, go, keep, linked, paired, patch_load, patch_touch, scenes_open, tell
- called by: act, bank, bank_event, control, data, home_event, loop_event, midi_rest, one_setting, record, reset_step, stored

### patch_save

`int patch_save(int n, const char *name)`  (line 191)

- **needs**: main loop; name ends with a zero
- **gives**: 0; the patch in use, its scenes with it, is stored as n under that name and is now patch n; told
- **touches**: the flash, G.p.name, G.s.patch
- **fails**: n outside 0..255 does nothing; when the flash refuses, patch_put() (scenes.c) says so, not this
- calls: copy, editor_tell, keep, memcpy, patch_put, patch_touch
- called by: act_event, store

### settings_poll

`void settings_poll(void)`  (line 195)

- **needs**: main loop
- **gives**: the settings are in the flash about 0.12 s after the last change, however many there were
- **touches**: record 0 of the log, G.dirty
- **fails**: a power cut before that loses the last changes, never the settings
- calls: log_write, millis
- called by: main_step

### settings_apply

`void settings_apply(void)`  (line 198)

- **needs**: G.s holds good settings
- **gives**: input, light, drums and looper stand as the settings say; drums and looper are stopped
- **touches**: control bytes, the light, the input's switches
- **fails**: never
- calls: drum_pick, loop_flag, loop_long, loop_place, loop_tempo, v_input, v_light
- called by: data, reset_step

### defaults

`static void defaults(void)`  (line 205)

- **needs**: main loop
- **gives**: G.s holds the settings of a new pedal; the language stays
- **touches**: G.s, not the flash
- **fails**: never
- calls: copy, memcpy, memset
- called by: data, reset_step

### reset_start

`int reset_start(int what)`  (line 211)

- **needs**: what: 0 settings, 1 factory patches, 2 everything, 3 to 5 one footswitch layout
- **gives**: 0 when it goes on in steps, 100 when it is done already (layouts); told
- **touches**: G.reset, a layout and the settings record
- **fails**: 100 and nothing done for another number
- calls: log_write, memcpy, tell
- called by: feet_event, one_setting, reset_event

### reset_step

`int reset_step(void)`  (line 212)

- **needs**: reset_start(); called until it gives 100
- **gives**: one step: a patch written or cleared, or the end; percent done, told
- **touches**: patches, settings, captures and own cabinets as chosen; the flash
- **fails**: a power cut in the middle leaves whole records, some new and some old: start it again
- calls: cab_drop, cap_drop, defaults, flash_read, lim, log_erase, log_write, old_layout, patch_select, settings_apply, tell
- called by: reset_run

## engine/store.c

### job

`static int job(int kind, int seq, uint32_t at, void *data, uint32_t n)`  (line 9)

- **needs**: flash_start(); seq a filled place of the table; data and n as v_flexspi() wants them
- **gives**: 0 when the command is done
- **touches**: the chip as the command says
- **fails**: the number v_flexspi() gives
- calls: v_flexspi
- called by: boot_guard, flash_erase, flash_read, flash_uid, flash_write, idle

### idle

`static void idle(void)`  (line 10)

- **needs**: a clearing or writing was started
- **gives**: the chip has finished
- **touches**: nothing
- **fails**: returns at the first error of the bus; waits without limit for a chip that says it is busy
- calls: job
- called by: flash_erase, flash_write

### flash_erase

`int flash_erase(void *dev, uint32_t at)`  (line 11)

- **needs**: at: a 4 KB sector's start that is ours to clear; not checked here but for the boot loader's place. Main loop only
- **gives**: 0; the sector reads ff
- **touches**: those 4096 bytes; about 45 ms, 400 at most by the data sheet
- **fails**: -1 below 0x20000 unless boot_write() is at work; not 0 when the chip did not take the command; the content is then as before or unknown
- calls: idle, job
- called by: boot_entry, boot_sector, boot_write, enter_, give_up, log_open, log_write, shelf_open, shelf_put

### flash_write

`int flash_write(void *dev, uint32_t at, const void *from, uint32_t n)`  (line 12)

- **needs**: the stretch is ours and cleared; writing only turns 1 into 0. Not checked here but for the boot loader's place. Main loop only
- **gives**: 0; the n bytes are written, page by page
- **touches**: exactly those bytes
- **fails**: -1 below 0x20000 unless boot_write() is at work; not 0 at the first page that fails, those before are written; whether the content is right is for flash_is() to say
- calls: idle, job
- called by: boot_entry, boot_sector, enter_, log_erase, log_open, log_write, put16, shelf_drop, shelf_open, shelf_put

### flash_read

`int flash_read(void *dev, uint32_t at, void *to, uint32_t n)`  (line 16)

- **needs**: n bytes at to
- **gives**: 0; n bytes read from the chip itself, not from the cache
- **touches**: to
- **fails**: -1; to is then only partly filled
- calls: job
- called by: enter_, entry, flash_is, log_erase, log_open, log_read, log_write, patch_load, patch_name_of, reset_step, shelf_open

### flash_uid

`int flash_uid(void *dev, void *to)`  (line 17)

- **needs**: 8 bytes at to
- **gives**: 0; the flash chip's own number
- **touches**: to
- **fails**: not 0; per-unit value, never to be sent or shown
- calls: job

### flash_is

`static int flash_is(uint32_t at, const void *want, uint32_t n)`  (line 18)

- **needs**: n bytes at want
- **gives**: 1 when the flash holds exactly these bytes
- **touches**: its own buffer of 256 bytes
- **fails**: 0 when a byte differs or cannot be read
- calls: flash_read
- called by: boot_entry, boot_sector, boot_write, enter_, log_write, shelf_put

### put16

`static void put16(uint32_t at, uint16_t v)`  (line 21)

- **needs**: at even; the two bytes can become v by clearing bits only
- **gives**: the two bytes are v
- **touches**: two bytes of the flash
- **fails**: silent; what depends on it is looked at again at the next start
- calls: flash_write
- called by: enter_, log_open, log_write, shelf_open

### block

`static uint32_t block(int b)`  (line 27)

- **needs**: b 0 to 127
- **gives**: the place of that block of the log
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: give_up, log_erase, log_open, log_read, log_write

### give_up

`static void give_up(int b)`  (line 28)

- **needs**: b 1 to 127, no longer wanted
- **gives**: the block is clear and free
- **touches**: that sector, spare
- **fails**: as flash_erase(); a block that would not clear is found again at the next start
- calls: block, flash_erase
- called by: log_open

### log_open

`void log_open(void)`  (line 29)

- **needs**: flash_start(); once at start
- **gives**: the log is there (made anew when its head is not ours), where, turn and spare tell where each group lies; of two copies left by a power cut the newer counts and the older is cleared
- **touches**: those tables; flash 0x780000 to 0x7fffff only when it is new or something was left half done
- **fails**: blocks marked as worn are left alone; a block that cannot be understood is cleared
- calls: block, flash_erase, flash_read, flash_write, give_up, memset, put16
- called by: stores_open

### log_read

`int log_read(int r, void *to, int n)`  (line 39)

- **needs**: r 0 to 299, n bytes at to
- **gives**: how many bytes were read, at most 1356
- **touches**: to
- **fails**: 0 when there is no such record or it cannot be read
- calls: block, flash_read
- called by: data, patch_load, patch_name_of, scenes_read

### log_write

`int log_write(int r, const void *from, int n)`  (line 42)

- **needs**: log_open(); r 0 to 299, n above 0; main loop only
- **gives**: n; the record is in the flash, read back and compared, the two others of its group moved along unchanged. Until the very last step the old block counts, so a power cut leaves the old or the new, never neither
- **touches**: one free block written, the old one marked as given up; page_, the tables
- **fails**: 0 when r or n is wrong or no free block holds it; the old record then stays. A block that does not keep what is written is marked as worn and the next one taken
- calls: block, flash_erase, flash_is, flash_read, flash_write, memcpy, memset, put16
- called by: data, record, record_put, reset_start, reset_step, settings_poll

### log_erase

`int log_erase(int r)`  (line 54)

- **needs**: r 0 to 299
- **gives**: the record counts as empty; when its group is empty its block is free. Always 0
- **touches**: the head of that block
- **fails**: nothing happens when there is no such record
- calls: block, flash_read, flash_write
- called by: reset_step

### entry_at

`static uint32_t entry_at(int s, int index, int n)`  (line 65)

- **needs**: s 0 captures, 1 cabinets; index 0 to 2
- **gives**: the place of entry n in that index sector
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: enter_, entry, shelf_drop

### entry

`static int entry(int s, int n, entry_t *e)`  (line 66)

- **needs**: s 0 or 1; room at e
- **gives**: 1 and the entry at e when n is a valid one
- **touches**: the entry at e
- **fails**: 0 when n is out of range, empty, or cannot be read
- calls: entry_at, flash_read
- called by: shelf_data, shelf_drop, shelf_open, shelf_put, shelf_rename, shelf_text

### shelf_open

`static void shelf_open(int s)`  (line 67)

- **needs**: flash_start(); s 0 or 1; once at start
- **gives**: the shelf's index in use is known, taken tells which places hold data
- **touches**: sh; the first index sector when the shelf is new; one mark when two were in use after a power cut
- **fails**: index -1 when none is in use: everything on it counts as empty and nothing can be stored
- calls: entry, flash_erase, flash_read, flash_write, memset, put16
- called by: stores_open

### shelf_data

`static uint32_t shelf_data(int s, int n)`  (line 74)

- **needs**: shelf_open(s)
- **gives**: the flash address of the data of entry n
- **touches**: nothing
- **fails**: 0 when there is none
- calls: entry
- called by: cab_data, cab_empty, cap_data, cap_empty

### shelf_text

`static int shelf_text(int s, int n, char *to, int len, int class)`  (line 75)

- **needs**: shelf_open(s); len letters at to
- **gives**: 0; the entry's name or class, ended with a zero, at most 15 letters
- **touches**: to
- **fails**: -1 when there is no such entry, to as it was
- calls: copy, entry
- called by: cab_class, cab_name, cap_name

### shelf_drop

`static int shelf_drop(int s, int n)`  (line 76)

- **needs**: shelf_open(s); main loop only
- **gives**: 0; the entry is gone, its place free
- **touches**: one byte of the index
- **fails**: -1 when there is none
- calls: entry, entry_at, flash_write
- called by: cab_drop, cap_drop

### enter_

`static int enter_(int s, int n, const entry_t *e)`  (line 77)

- **needs**: shelf_open(s), index in use; e a whole entry with a place whose data is there already
- **gives**: 0; entry n is e. When its place in the index was used before, the whole index goes to another sector, which counts only when it is complete
- **touches**: index sectors, page_, sh
- **fails**: -1 when the flash does not hold what was written: the old index still counts
- calls: entry_at, flash_erase, flash_is, flash_read, flash_write, memcpy, put16
- called by: shelf_put, shelf_rename

### made

`static entry_t made(int n, int place, const char *name, const char *class)`  (line 83)

- **needs**: texts that end with a zero
- **gives**: an entry with that number, place, name and class, cut to 15 letters, all else zero
- **touches**: nothing
- **fails**: never
- calls: copy, memset
- called by: shelf_put, shelf_rename

### shelf_put

`static int shelf_put(int s, int n, const char *name, const char *class, const void *data, uint32_t bytes)`  (line 84)

- **needs**: shelf_open(s); bytes at data; main loop only
- **gives**: 0; the data is in a free place, read back, and entry n leads to it; the old place is free afterwards. The cache no longer holds what was there
- **touches**: one place of the shelf, its index, sh
- **fails**: -1 when n is wrong, no place is free or the flash does not hold it: entry n stays what it was
- calls: enter_, entry, flash_erase, flash_is, flash_write, made
- called by: cab_put, cap_put

### shelf_rename

`static int shelf_rename(int s, int n, const char *name, const char *class)`  (line 90)

- **needs**: shelf_open(s)
- **gives**: 0; entry n has the new name and class, its data stays
- **touches**: the index
- **fails**: -1 when there is no such entry or the index cannot be written
- calls: enter_, entry, made
- called by: cab_rename, cap_rename

### cap_name

`int cap_name(int n, char *to, int len)`  (line 93)

- **needs**: len letters at to
- **gives**: 0; the name of capture n, empty when its place is
- **touches**: to
- **fails**: -1 for an n outside 0 to 9
- calls: copy, shelf_text
- called by: capture_name, record

### cap_data

`const uint32_t *cap_data(int n)`  (line 94)

- **needs**: stores_open()
- **gives**: the address of capture n's 8192 bytes, to be read where they lie
- **touches**: nothing
- **fails**: the address of silence when the place is empty
- calls: shelf_data
- called by: capture_name, cost_now, record

### cap_empty

`int cap_empty(int n)`  (line 95)

- **needs**: stores_open()
- **gives**: 1 when place n holds no capture
- **touches**: nothing
- **fails**: 1 for a wrong n too
- calls: shelf_data
- called by: record

### cap_drop

`int cap_drop(int n)`  (line 95)

- **needs**: stores_open(); main loop only
- **gives**: 0; the place is empty
- **touches**: the index of the captures
- **fails**: -1 when it was empty already
- calls: shelf_drop
- called by: one_setting, reset_step

### cap_put

`int cap_put(int n, const char *name, const void *data, uint32_t bytes)`  (line 96)

- **needs**: up to 8192 bytes at data; main loop only
- **gives**: 0; the capture is stored under that name
- **touches**: one place in flash 0x4c8000 to 0x4dffff, the index
- **fails**: -1, see shelf_put()
- calls: shelf_put
- called by: record

### cap_rename

`int cap_rename(int n, const char *name)`  (line 96)

- **needs**: stores_open(); main loop only
- **gives**: 0; the new name
- **touches**: the index
- **fails**: -1 when the place is empty
- calls: shelf_rename
- called by: record

### cabs

`int cabs(void)`  (line 100)

- **needs**: the cabinets of the image at flash 0x700000
- **gives**: how many the list has, the user's 20 places among them
- **touches**: nothing
- **fails**: 0 when the head is not ours: then there are no cabinets
- calls: nothing of ours
- called by: cab, cab_of, fx_category, fx_count, fx_name

### cab

`static const cab_t *cab(int n)`  (line 100)

- **needs**: nothing
- **gives**: the list's entry n
- **touches**: nothing
- **fails**: 0 when there is none
- calls: cabs
- called by: cab_class, cab_data, cab_empty, cab_id, cab_knob, cab_name, cab_of

### cab_id

`uint32_t cab_id(int n)`  (line 101)

- **needs**: nothing
- **gives**: the id of cabinet n, as patches keep it
- **touches**: nothing
- **fails**: 0 for a wrong n
- calls: cab
- called by: fx_id

### cab_of

`int cab_of(uint32_t id)`  (line 101)

- **needs**: nothing
- **gives**: the place of the cabinet with that id
- **touches**: nothing
- **fails**: -1 when none has it
- calls: cab, cabs
- called by: aim, fx_select, patch_select, proc, start

### cab_knob

`float cab_knob(int n, int k)`  (line 101)

- **needs**: nothing
- **gives**: the start value of knob k of cabinet n
- **touches**: nothing
- **fails**: 0 for a wrong n or k
- calls: cab
- called by: chosen, knob_put, patch_empty

### cab_name

`int cab_name(int n, char *to, int len)`  (line 102)

- **needs**: len letters at to
- **gives**: 0; the name, the user's own for a filled place
- **touches**: to
- **fails**: -1 and "Invalid" for a wrong n
- calls: cab, copy, shelf_text
- called by: fx_name, record

### cab_class

`int cab_class(int n, char *to, int len)`  (line 103)

- **needs**: len letters at to
- **gives**: 0; the group it is listed under
- **touches**: to
- **fails**: -1 and "Invalid" for a wrong n
- calls: cab, copy, shelf_text
- called by: fx_category

### cab_data

`uint32_t cab_data(int n)`  (line 104)

- **needs**: stores_open()
- **gives**: the address of the 1024 samples of cabinet n
- **touches**: nothing
- **fails**: the address of silence for an empty or wrong place
- calls: cab, shelf_data
- called by: engine_apply

### cab_empty

`int cab_empty(int n)`  (line 107)

- **needs**: stores_open()
- **gives**: 1 when n holds no cabinet
- **touches**: nothing
- **fails**: 1 for a wrong n
- calls: cab, shelf_data
- called by: record

### cab_drop

`int cab_drop(int n)`  (line 107)

- **needs**: stores_open(); main loop only
- **gives**: 0; the user's place is empty
- **touches**: the index of the cabinets
- **fails**: -1 for one of the image (below 70), which are never written, or an empty place
- calls: shelf_drop
- called by: one_setting, reset_step

### cab_put

`int cab_put(int n, const char *name, const void *data, uint32_t bytes)`  (line 107)

- **needs**: up to 4096 bytes at data; main loop only
- **gives**: 0; stored in the user's place n
- **touches**: one place in flash 0x753000 to 0x77ffff, the index
- **fails**: -1 for one of the image, or see shelf_put()
- calls: shelf_put
- called by: record

### cab_rename

`int cab_rename(int n, const char *name)`  (line 108)

- **needs**: stores_open(); main loop only
- **gives**: 0; the new name
- **touches**: the index
- **fails**: -1 for one of the image or an empty place
- calls: shelf_rename
- called by: record

### stores_open

`void stores_open(void)`  (line 109)

- **needs**: flash_start(); once at start
- **gives**: log and both shelves can be used
- **touches**: what log_open() and shelf_open() touch
- **fails**: never by itself
- calls: log_open, shelf_open
- called by: data

## engine/tuner.c

### e_log2

`float e_log2(float v)`  (line 11)

- **needs**: v above 0
- **gives**: log to the base 2, exact to about 1e-7
- **touches**: nothing
- **fails**: no meaning for 0 or less
- calls: nothing of ours
- called by: e_tuner, result

### exp2_

`static float exp2_(float v)`  (line 12)

- **needs**: v -126 to 127
- **gives**: 2 to the power v
- **touches**: nothing
- **fails**: no meaning outside
- calls: nothing of ours
- called by: e_tuner

### sin_

`static double sin_(double a)`  (line 13)

- **needs**: a within about -pi to pi
- **gives**: sine, exact to a double's last few digits
- **touches**: nothing
- **fails**: loses accuracy outside
- calls: nothing of ours
- called by: cos_, window

### cos_

`static double cos_(double a)`  (line 14)

- **needs**: as sin_()
- **gives**: cosine
- **touches**: nothing
- **fails**: loses accuracy outside
- calls: sin_
- called by: window

### angle

`static float angle(float im, float re)`  (line 15)

- **needs**: two numbers, not both 0
- **gives**: the angle of the point (re, im) in turns, -0.5 to 0.5
- **touches**: nothing
- **fails**: 0 or so for both 0
- calls: absf
- called by: window

### window

`static void window(int k, int end, int n, double f)`  (line 21)

- **needs**: k 0 to 2; n samples before end lie in the ring; f in turns a sample
- **gives**: ph[k]: the phase of that frequency there, against a wave that runs on through all windows
- **touches**: ph
- **fails**: never
- calls: angle, cos_, sin_
- called by: e_tuner

### wrap1

`static float wrap1(float a)`  (line 26)

- **needs**: a a number of turns
- **gives**: the same angle, -0.5 to 0.5
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: e_tuner

### between

`static float between(int i, int e)`  (line 29)

- **needs**: i 0 to 224, e 0 to 7 eighths
- **gives**: the curve between its points
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: peak

### peak

`static float peak(int i, float *h)`  (line 30)

- **needs**: i within the curve, room at h
- **gives**: where within a step of i it is highest, and at h how high
- **touches**: the number at h
- **fails**: never
- calls: between
- called by: e_tuner, run

### result

`static void result(float f)`  (line 35)

- **needs**: f the pitch in turns a sample at 5512.5 Hz
- **gives**: the shown pitch follows, calmly when it holds, at once when it jumps twice
- **touches**: show, prev, good, bad, silent
- **fails**: one stray value is left out
- calls: absf, e_log2
- called by: e_tuner

### e_tuner

`void e_tuner(const float *in, int n, int ref)`  (line 41)

- **needs**: the audio interrupt, once a block while it listens; in 64 frames in pairs (left counts), ref the A in Hz
- **gives**: every 32 blocks a new pitch; note, cents and Hz stand in TUNE_OUT and for tuner_now()
- **touches**: the tuner's state, TUNE_OUT
- **fails**: ok is 0 until two windows in a row agree, and after four without a pitch; below -90 dB it does not listen
- calls: e_log2, exp2_, peak, result, window, wrap1
- called by: e_frame

### tuner_now

`void tuner_now(pitch_t *p)`  (line 70)

- **needs**: room at p
- **gives**: the last result
- **touches**: the memory at p
- **fails**: never; may be read while it is written: the next picture puts it right
- calls: nothing of ours

## engine/usb.c

### usb_go

`INSIDE static void usb_go(int q, uint32_t at, uint32_t n)`  (line 23)

- **needs**: q: endpoint * 2, + 1 towards the computer; opened; n bytes at at, in memory without a cache, untouched until it is done
- **gives**: the transfer waits for the computer; busy is set
- **touches**: the descriptor and head of q, PRIME
- **fails**: does nothing while one is under way on q; a new request on endpoint 0 may take its place, which usb_request() clears up
- calls: nothing of ours
- called by: irq_usb, midi_ready, midi_sent, usb_answer, usb_request, usb_sound, usb_sound_in, usb_sound_out, usb_standard, v_usb_in, v_usb_out

### usb_flush

`static void usb_flush(uint32_t b)`  (line 28)

- **needs**: b: bits of endpoints
- **gives**: nothing of theirs waits any more
- **touches**: the controller
- **fails**: gives up after 100 tries
- calls: nothing of ours
- called by: usb_close, usb_open, usb_request, usb_standard

### usb_close

`static void usb_close(int q)`  (line 29)

- **needs**: q 2 to 7
- **gives**: the endpoint answers no more, nothing waits, its head is empty
- **touches**: the controller, busy[q]
- **fails**: never
- calls: put, usb_flush
- called by: usb_fresh, usb_open, usb_silent, usb_sound

### usb_open

`static void usb_open(int q, uint32_t kind, uint32_t most)`  (line 30)

- **needs**: kind CONTROL, ISO or BULK, most: bytes in a packet
- **gives**: the endpoint is on, counting its packets from the start; endpoints above 0 were closed first
- **touches**: the controller, its head
- **fails**: never
- calls: put, usb_close, usb_flush
- called by: midi_ready, usb_fresh, usb_sound

### usb_sound_out

`INSIDE static void usb_sound_out(void)`  (line 43)

- **needs**: the sound's setting towards the computer is open; called from the USB interrupt or at the opening
- **gives**: the next packet waits: 5 or 6 frames so that 44100 a second go out on average, in the form the computer has chosen, taken out of the recording ring
- **touches**: the ring's count, TURN_, TO_PC
- **fails**: when the ring holds too little the packet is shorter, down to empty
- calls: usb_go
- called by: irq_usb

### usb_sound_in

`INSIDE static void usb_sound_in(uint32_t bytes)`  (line 51)

- **needs**: a packet of bytes lies at FROM_PC; from the USB interrupt
- **gives**: its frames are in the playing ring, the next packet is awaited
- **touches**: the ring's place and count, FROM_PC
- **fails**: when the ring is full the count stays at its most and the oldest frames are overwritten
- calls: usb_go
- called by: irq_usb

### usb_sound

`static void usb_sound(int face, int alt)`  (line 57)

- **needs**: face 1 (to the computer) or 2 (from it), alt 0 to 2
- **gives**: the stream is closed, or opened from silence: its volumes start at 0 and rise in frame.c
- **touches**: that endpoint, the gains at 0x2026688c or 0x202668a4, READY_, TURN_
- **fails**: never
- calls: usb_close, usb_go, usb_open
- called by: usb_standard

### usb_gains

`static void usb_gains(void)`  (line 61)

- **needs**: us.rec and us.play hold 0 to 100
- **gives**: the volumes frame.c multiplies with: overall times lane, 0 when muted
- **touches**: 0x2025e490 on, ten numbers
- **fails**: never
- calls: nothing of ours
- called by: usb_volume, v_usb_mode

### midi_ready

`static void midi_ready(void)`  (line 67)

- **needs**: after a reset or a configuration
- **gives**: both MIDI endpoints are open and empty, a packet from the computer is awaited
- **touches**: endpoints 6 and 7, us.mid*
- **fails**: whatever had not been read or sent is lost
- calls: usb_go, usb_open
- called by: usb_fresh, usb_standard

### v_usb_on

`int v_usb_on(void)`  (line 68)

- **needs**: nothing
- **gives**: 1 when a computer has set us up, else 0
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: editor_push, editor_tell

### v_usb_in

`int v_usb_in(void *to, int room)`  (line 69)

- **needs**: room bytes at to, or to = 0 to ask how many wait
- **gives**: how many bytes of USB MIDI (groups of four) were taken; when the packet is used up the next one is asked for
- **touches**: to, us.mid*; interrupts off for a moment
- **fails**: 0 when nothing waits
- calls: memcpy, usb_go, v_lock, v_unlock
- called by: editor_poll

### v_usb_out

`int v_usb_out(const void *m, int n)`  (line 72)

- **needs**: n bytes in groups of four at m, or m = 0 to ask for the room
- **gives**: n when all were taken; they go out in order
- **touches**: MIDI_OUT, us.mid*; interrupts off for a moment
- **fails**: 0 and nothing taken when they do not all fit, or USB is not up
- calls: memcpy, usb_go, v_lock, v_unlock
- called by: editor_push, midi_out

### midi_sent

`static void midi_sent(uint32_t n)`  (line 76)

- **needs**: n bytes of what was sent are gone; from the USB interrupt
- **gives**: the rest is sent, or the buffer is empty again
- **touches**: us.mid*
- **fails**: never
- calls: usb_go
- called by: irq_usb

### give_

`static int give_(const void *from, int n)`  (line 98)

- **needs**: n up to 512 bytes at from
- **gives**: they stand in ANSWER; returns n
- **touches**: ANSWER
- **fails**: never; more than 512 is not caught, no caller has it
- calls: nothing of ours
- called by: describe, usb_volume

### describe

`static int describe(int kind, int i, int language)`  (line 99)

- **needs**: kind and number as the computer asks, language 0x409 for texts
- **gives**: the length of the description, which stands in ANSWER
- **touches**: ANSWER
- **fails**: -1 for one we do not have: the request is refused
- calls: give_
- called by: usb_standard

### usb_silent

`static void usb_silent(void)`  (line 103)

- **needs**: nothing
- **gives**: both sound streams are closed
- **touches**: endpoints 2 and 3, us.alt
- **fails**: never
- calls: usb_close
- called by: usb_standard

### usb_standard

`static int usb_standard(const uint8_t *r)`  (line 104)

- **needs**: r: the eight bytes of a standard request
- **gives**: carried out; the length of the answer in ANSWER, 0 for just yes
- **touches**: us, ANSWER, the controller
- **fails**: -1: refused, nothing changed
- calls: describe, midi_ready, put, usb_flush, usb_go, usb_silent, usb_sound
- called by: usb_request

### usb_volume

`static int usb_volume(const uint8_t *r, const volatile uint8_t *data)`  (line 119)

- **needs**: r: a request to the sound's volumes or clock; data: what came with it, or 0
- **gives**: the volume or mute is set or its value stands in ANSWER; its length
- **touches**: us.rec, us.play, the gains
- **fails**: -1 for a place, kind or rate we do not have
- calls: give_, usb_gains
- called by: irq_usb, usb_request

### usb_answer

`static void usb_answer(int n)`  (line 125)

- **needs**: n: length of the answer in ANSWER, or -1
- **gives**: it goes out, never longer than asked for, with an empty packet behind it when needed; or the request is refused
- **touches**: endpoints 0 and 1
- **fails**: never
- calls: put, usb_go
- called by: irq_usb, usb_request

### usb_request

`static void usb_request(void)`  (line 129)

- **needs**: a request has come (SETUP)
- **gives**: it is answered, refused, or its data awaited; read again if another came while it was read
- **touches**: endpoints 0 and 1, us
- **fails**: never
- calls: memcpy, put, usb_answer, usb_flush, usb_go, usb_standard, usb_volume
- called by: irq_usb

### usb_fresh

`static void usb_fresh(void)`  (line 135)

- **needs**: the bus was reset
- **gives**: as after switching on: no address, only requests and MIDI's endpoints answer, sound is off
- **touches**: the controller, us
- **fails**: never
- calls: midi_ready, usb_close, usb_open
- called by: irq_usb

### irq_usb

`INSIDE void irq_usb(void)`  (line 138)

- **needs**: entered by USB at level 4, or called when the cable changes
- **gives**: all that is marked is dealt with: cable, reset, requests, transfers that are done
- **touches**: the controller, us, the rings
- **fails**: a transfer that is marked done but still active after 200 looks is left for the next time
- calls: midi_sent, usb_answer, usb_fresh, usb_go, usb_request, usb_sound_in, usb_sound_out, usb_volume
- runs in an interrupt

### v_usb_mode

`int v_usb_mode(int legacy)`  (line 152)

- **needs**: v_timer(), v_clocks(); legacy 0: six lanes and MIDI, else plain stereo without MIDI. Called at start and when Setup changes it
- **gives**: the computer sees a new device of that kind; volumes stay; 1
- **touches**: the controller, its transceiver, us, NVIC
- **fails**: gives up waiting for the reset after a million looks and goes on
- calls: irq_on, put, usb_gains, v_wait
- called by: data, usb_legacy_set

## engine/wire.c

### at_

`static uint8_t at_(uint32_t i)`  (line 10)

- **needs**: i: a running count, not a place
- **gives**: the byte of the queue at that count
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: editor_push

### editor_push

`void editor_push(void)`  (line 11)

- **needs**: from the main loop, or from editor_tell()
- **gives**: as many pieces of 185 bytes of the waiting messages as USB takes now are gone, in order
- **touches**: the queue, USB's outgoing buffer
- **fails**: without a computer all that waits is thrown away; when USB is full the rest waits for the next call
- calls: at_, memcpy, v_usb_on, v_usb_out
- called by: editor_poll, editor_tell, main_step

### editor_tell

`int editor_tell(const void *m, int n, int kind)`  (line 21)

- **needs**: n bytes of whole records at m, kind GET or SET_; not from an interrupt
- **gives**: 0; the message waits or is gone
- **touches**: the queue
- **fails**: -1 when the queue (32 KB) has no room: the message is lost; 0 and nothing kept when no computer is there
- calls: editor_push, v_usb_on
- called by: chosen, ctrl_tell, exp_tell, geq_put, knob_tell, order_tell, patch_save, quick_tell, send, tell

### same

`static int same(const uint8_t *a, const uint8_t *b, int n)`  (line 27)

- **needs**: n bytes at both
- **gives**: 1 when all are equal
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: frame

### frame

`static int frame(const uint8_t *f, int n)`  (line 29)

- **needs**: f: n bytes from f0 to f7
- **gives**: the length of the message that is complete with this piece; it stands in in_, 64 zeros behind it
- **touches**: in_, want_, got_
- **fails**: 0 when it is not ours, not complete yet, or its lengths do not fit together: then what was collected is thrown away. A piece that comes twice is counted twice and spoils the message; the sender asks again
- calls: memset, same
- called by: bank_run, boot_run, cal_run, check_run, drums_run, edit_run, editor_poll, feet_run, geq_run, home_run, loop_run, midi_run, move_run, over_run and 5 more

### editor_poll

`void editor_poll(void)`  (line 34)

- **needs**: the main loop; e_usb() and message() ready
- **gives**: what came over USB is sorted: notes and controls to e_usb(), one whole message at most to message(), the rest stays for the next call
- **touches**: its buffers, what those two touch
- **fails**: SysEx longer than 512 bytes in one piece is cut and does not fit frame(); it does no harm
- calls: e_usb, editor_push, frame, message, v_usb_in
- called by: main_step

## engine/core.h

### lim

`static inline int lim(int v, int a, int b)`  (line 15)

- **needs**: nothing
- **gives**: v, not below a and not above b; b wins when b is below a
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: bright_set, common_binds, control, drum_bpm_set, drum_genre, drum_pick, drum_style, exp_place, in_words, input_type_set, knob_words, loop_level_set, loop_pos_set, midi_ch_set and 6 more

### limf

`static inline float limf(float v, float a, float b)`  (line 16)

- **needs**: v a number
- **gives**: v, not below a and not above b
- **touches**: nothing
- **fails**: never; a v that is no number (NaN) comes back as it is
- calls: nothing of ours
- called by: bound, geq_put, knob_put

### tell

`static void tell(int kind, int what, int v)`  (line 17)

- **needs**: not from an interrupt
- **gives**: the editor on the computer learns of a change: record kind with two numbers
- **touches**: the editor's outgoing messages
- **fails**: dropped when no editor listens
- calls: editor_tell
- called by: clock_out_set, clock_source_set, drum_genre_set, drum_index_set, drum_on_set, drum_style_set, drum_tempo, drum_vol_set, exp1_page_set, exp2_foot_set, foot_mode_set, foot_set, geq_on_set, input_type_set and 22 more

### copy

`static int copy(char *to, const char *s, int len)`  (line 18)

- **needs**: len bytes at to; s ends with a zero
- **gives**: the text at to, cut to len - 1 letters, ends with a zero; 0
- **touches**: to
- **fails**: nothing is written for len 0 or less
- calls: nothing of ours
- called by: act_event, cab_class, cab_name, cap_name, defaults, fx_category, fx_name, geq_text, in_words, knob_name, knob_words, made, number, patch_empty and 7 more

## engine/engine.h

### absf

`static inline float absf(float x)`  (line 30)

- **needs**: a number
- **gives**: its size without the sign
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: angle, e_loop, ease, equalise, outputs, pretend, put, result, store, toward
