# Contracts: ui

**needs**: the caller's duty. **gives**: what holds afterwards, and the value. **touches**: all it changes. **fails**: what it does when something goes wrong. The lines below them come from the source by themselves.

## ui/check.c

### lit

`static void lit(int id, int x, int y, int w, const char *s, int on)`  (line 9)

- **needs**: draw_check(); id a free cell
- **gives**: a field with its name, green once it has answered
- **touches**: the picture
- **fails**: never
- calls: cell, chip, hash
- called by: draw_check

### fact

`static void fact(int id, int x, int y, const char *n, const char *v, int good)`  (line 10)

- **needs**: draw_check(); good -1, 0, 1
- **gives**: a line: name and value, red, plain or green
- **touches**: the picture
- **fails**: a value too long is cut
- calls: box, cell, hash, text
- called by: draw_check

### version

`static void version(char *to, int whose, uint32_t v)`  (line 11)

- **needs**: room for 24 letters at to
- **gives**: the boot loader's name and version
- **touches**: to
- **fails**: "unknown"
- calls: cpy, num
- called by: draw_boot, draw_check

### draw_check

`static void draw_check(void)`  (line 12)

- **needs**: frame()
- **gives**: the hardware check; with ck.color one color over all of the display
- **touches**: the picture
- **fails**: never
- calls: box, cell, cpy, fact, len, lit, num, page, text, text_right, version

### check_event

`static int check_event(uint8_t *ctx, const ev_t *e)`  (line 26)

- **needs**: the check is on show
- **gives**: the key, knob or pedal is ticked off; PARA held: the display's colors, pressed: the next; BACK and SAVE held: home
- **touches**: ck, the screen
- **fails**: everything else is swallowed: nothing in the pedal is changed by trying it
- calls: clamp, iabs, screen_go

### check_create

`int check_create(uint8_t *ctx, void *arg)`  (line 35)

- **needs**: screen_go()
- **gives**: nothing is ticked off yet; the guitar goes through dry
- **touches**: ck, hl, the engine's mode, the keys' meaning
- **fails**: never
- calls: engine_set, enter, health_look, health_midi, millis

### check_run

`void check_run(uint8_t *ctx)`  (line 36)

- **needs**: the check is on show, 25 times a second
- **gives**: the lamps' next color each 0.7 s; the measured lines; the picture
- **touches**: the lamps, hl
- **fails**: never
- calls: frame, health_step, led, millis

### check_exit

`int check_exit(uint8_t *ctx)`  (line 37)

- **needs**: screen_go()
- **gives**: lamps off, effects on, MIDI in as before
- **touches**: the lamps, the engine's mode
- **fails**: never
- calls: engine_set, health_midi, leave, led

### draw_boot

`static void draw_boot(void)`  (line 41)

- **needs**: frame()
- **gives**: the question, "writing", or what came of it
- **touches**: the picture
- **fails**: never
- calls: cell, hints, page, text, version

### boot_event

`static int boot_event(uint8_t *ctx, const ev_t *e)`  (line 48)

- **needs**: the question is on show
- **gives**: SAVE held: yes; BACK: home, while nothing has been written or the old one still stands
- **touches**: bt_state, the screen
- **fails**: BACK does nothing while the start is not whole
- calls: screen_go

### boot_create

`int boot_create(uint8_t *ctx, void *arg)`  (line 52)

- **needs**: screen_go(), from boot_offer()
- **gives**: the question with the name of the one that waits
- **touches**: bt_state, hl, the keys' meaning
- **fails**: never
- calls: enter, health_look

### boot_run

`void boot_run(uint8_t *ctx)`  (line 53)

- **needs**: the question is on show
- **gives**: after a yes and three pictures: the writing, then a restart or what went wrong
- **touches**: see boot_go(); the volume goes to 0
- **fails**: see draw_boot()
- calls: boot_go, frame, master_set, restart_now

### check_register

`static void check_register(void)`  (line 57)

- **needs**: ui_register()
- **gives**: both screens are known
- **touches**: the list of screens
- **fails**: never
- calls: screen_register
- called by: ui_register

## ui/more.c

### faster

`static int faster(int v, int by)`  (line 5)

- **needs**: nothing
- **gives**: v, by times as much from four clicks at once on
- **touches**: nothing
- **fails**: never
- calls: iabs
- called by: drums_event, geq_turns, loop_event, midi_event, setup_turn

### head

`static void head(int id, const char *a, const char *b)`  (line 6)

- **needs**: texts end with a zero
- **gives**: title and a word beside it
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, hash, text
- called by: draw_cal, draw_drums, draw_feet, draw_midi, draw_reset, proc

### hints

`static void hints(int id, const char *a, const char *b, const char *c)`  (line 7)

- **needs**: texts end with a zero; "" for none
- **gives**: three tabs at the lower edge
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, chip, hash
- called by: draw_boot, draw_cal, draw_feet, draw_midi, draw_reset

### decibel

`static void decibel(item_t *t, const char *n, int v)`  (line 8)

- **needs**: -20 to 20
- **gives**: t shows a ring from the middle with dB
- **touches**: the item t
- **fails**: never
- calls: cpy, dial, len
- called by: setup_item

### yes

`static void yes(item_t *t, const char *n, int on, const char *a, const char *b)`  (line 9)

- **needs**: nothing
- **gives**: t shows the word for on or off
- **touches**: the item t
- **fails**: never
- calls: words
- called by: loop_item, setup_item

### foot_name

`static int foot_name(int f, char *to)`  (line 10)

- **needs**: 16 bytes at to
- **gives**: what a footswitch can do, in words; f
- **touches**: to
- **fails**: "None" for an unknown one
- calls: cpy
- called by: draw_feet, outside, setup_item

### foot_step

`static int foot_step(int f, int d, int kind)`  (line 16)

- **needs**: d 1 or -1; kind 0 press, 1 hold, 2 pair
- **gives**: the next function that may be there
- **touches**: nothing
- **fails**: begins anew from None for an unknown one
- calls: wrap
- called by: feet_event, setup_turn

### channel

`static void channel(item_t *t, const char *n, int c)`  (line 33)

- **needs**: nothing
- **gives**: t shows Off, All or the channel
- **touches**: the item t
- **fails**: never
- calls: cpy, num, words
- called by: audio_start, setup_item

### setup_item

`static void setup_item(int i, item_t *t)`  (line 34)

- **needs**: i 0..2
- **gives**: the i-th item of the page on show, name and value; the Input page also tells the load the kind of guitar chosen puts on the pickup
- **touches**: t
- **fails**: an unknown page: an empty item
- calls: aux_usb, bank_direct, bright, channel, clamp, clock_out, clock_source, cpy, decibel, dial, exp2_foot_function, exp_curve, foot_mode, foot_name, geq_get, geq_on, input_level, input_type, jack_mode, midi_ch, midi_knob_channel, midi_source, midi_transport, mon_level, mute_moving, no_cab, num, rec_level, rec_wet, scheme_get, sleep_get, usb_legacy, view_get, words, yes
- called by: draw_setup

### setup_turn

`static void setup_turn(int i, int v)`  (line 56)

- **needs**: i 0 to 2
- **gives**: that setting has moved
- **touches**: see its function in state.c
- **fails**: nothing where there is nothing
- calls: aux_usb_set, bank_direct_set, bright, bright_set, clamp, clock_out, clock_out_set, clock_source, clock_source_set, exp2_foot_function, exp2_foot_set, exp_curve, exp_curve_set, faster, foot_mode, foot_mode_set, foot_step, geq_on_set, geq_step, input_level, input_level_set, input_type, input_type_set, jack_mode, jack_mode_set, midi_ch, midi_ch_set, midi_knob_channel, midi_knob_channel_set, midi_source, midi_source_set, midi_transport, midi_transport_set, mon_level, mon_level_set, mute_moving_set, no_cab_set, rec_level, rec_level_set, rec_wet_set, scheme_get, scheme_set, sleep_get, sleep_set, usb_legacy, usb_legacy_set, view_set
- called by: setup_event

### draw_setup

`static void draw_setup(void)`  (line 75)

- **needs**: from frame()
- **gives**: the page of Setup
- **touches**: the frame buffer
- **fails**: never
- calls: aside, box, cell, chip, clamp, cpy, hash, item_draw, len, num, page, setup_item, text, text_right

### setup_event

`static int setup_event(uint8_t *ctx, const ev_t *e)`  (line 82)

- **needs**: from on_event()
- **gives**: pages, settings, PARA opens what lies behind
- **touches**: spg, the settings, the screen
- **fails**: 1 for what it does not want
- calls: screen_go, setup_turn, wrap

### setup_create

`int setup_create(uint8_t *ctx, void *arg)`  (line 88)

- **needs**: from screen_go()
- **gives**: the page that was open when we come back from one behind it, else the first
- **touches**: spg
- **fails**: never
- calls: enter, screen_before

### setup_run

`void setup_run(uint8_t *ctx)`  (line 89)

- **needs**: 25 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: frame

### draw_feet

`static void draw_feet(void)`  (line 94)

- **needs**: from frame()
- **gives**: what all switches and pairs of the set in use do
- **touches**: the frame buffer
- **fails**: never
- calls: cell, chip, clamp, cpy, foot_get, foot_mode, foot_name, hash, head, hints, hnum, page, round_box, text, to_knob

### feet_event

`static int feet_event(uint8_t *ctx, const ev_t *e)`  (line 104)

- **needs**: from on_event()
- **gives**: choosing a switch, its functions, the set, resetting it after a second press
- **touches**: the settings, fsel, fask
- **fails**: 1 for what it does not want
- calls: clamp, foot_get, foot_mode, foot_mode_set, foot_set, foot_step, reset_start, screen_go

### feet_create

`int feet_create(uint8_t *ctx, void *arg)`  (line 118)

- **needs**: from screen_go()
- **gives**: the first switch is chosen
- **touches**: fsel, fask
- **fails**: never
- calls: enter

### feet_exit

`int feet_exit(uint8_t *ctx)`  (line 119)

- **needs**: nothing
- **gives**: the names on the home screen are read anew
- **touches**: bank_of
- **fails**: never
- calls: leave

### feet_run

`void feet_run(uint8_t *ctx)`  (line 120)

- **needs**: 25 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: frame

### lg2

`static float lg2(float x)`  (line 125)

- **needs**: x above 0
- **gives**: its log to the base 2, enough for a picture
- **touches**: nothing
- **fails**: no meaning for 0 or less
- calls: nothing of ours
- called by: draw_geq, shape

### ex2

`static float ex2(float x)`  (line 126)

- **needs**: x -126 to 127
- **gives**: 2 to the power x, enough for a picture
- **touches**: nothing
- **fails**: no meaning outside
- calls: nothing of ours
- called by: draw_geq, shape

### warp

`static float warp(float f)`  (line 127)

- **needs**: f 0 to below 22050
- **gives**: tan(pi f / 44100)
- **touches**: nothing
- **fails**: grows without end near 22050
- calls: sin_turn
- called by: curve

### shape

`static float shape(int kind, float x, float q, float g)`  (line 128)

- **needs**: kind 0 low cut, 1 high cut, 2 bell, 3 low, 4 high shelf; x place over the band's own frequency; q above 0
- **gives**: the band's gain there in dB
- **touches**: nothing
- **fails**: never below about -90 dB
- calls: ex2, lg2, root
- called by: ctl, curve, proc

### curve

`static float curve(float f)`  (line 136)

- **needs**: gs holds the EQ's values
- **gives**: the whole EQ's gain at f in dB
- **touches**: nothing
- **fails**: never
- calls: shape, warp
- called by: draw_geq

### geq_item

`static void geq_item(int i, int *k, const char **n)`  (line 142)

- **needs**: i 0 to 2, room at k and n
- **gives**: which value of the EQ the knob turns and its name
- **touches**: the values at k, n
- **fails**: -1: nothing; -2: the switch
- calls: nothing of ours
- called by: draw_geq, geq_event

### draw_geq

`static void draw_geq(void)`  (line 143)

- **needs**: from frame()
- **gives**: the curve, the band's three values, the tabs
- **touches**: the frame buffer, gs
- **fails**: never
- calls: box, cell, clamp, cpy, curve, ex2, fit, geq_get, geq_item, geq_on, geq_text, hash, hnum, lg2, page, round_box, tabs_draw, text, to_knob

### geq_turns

`static int geq_turns(int k, int v)`  (line 156)

- **needs**: nothing
- **gives**: how many steps v clicks are: more at high frequencies
- **touches**: nothing
- **fails**: at least 1 a click
- calls: faster, geq_get, iabs
- called by: geq_event

### geq_event

`static int geq_event(uint8_t *ctx, const ev_t *e)`  (line 159)

- **needs**: from on_event()
- **gives**: bands, values, on and off, leaving; a shelf comes on when it is turned
- **touches**: the settings, gb
- **fails**: 1 for what it does not want
- calls: geq_get, geq_item, geq_on, geq_on_set, geq_step, geq_turns, screen_go, wrap

### geq_create

`int geq_create(uint8_t *ctx, void *arg)`  (line 169)

- **needs**: from screen_go()
- **gives**: the first page
- **touches**: gb
- **fails**: never
- calls: enter

### geq_run

`void geq_run(uint8_t *ctx)`  (line 170)

- **needs**: 25 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: frame

### draw_cal

`static void draw_cal(void)`  (line 174)

- **needs**: from frame()
- **gives**: what to do with the pedal now, and where it stands
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, clamp, head, hints, page, round_box, text

### cal_event

`static int cal_event(uint8_t *ctx, const ev_t *e)`  (line 181)

- **needs**: from on_event()
- **gives**: heel, toe and hard press are measured in turn, then stored
- **touches**: cstep, cok, the settings
- **fails**: when the ends are too close it says so and the old ones stay
- calls: exp_store, screen_go

### cal_create

`int cal_create(uint8_t *ctx, void *arg)`  (line 190)

- **needs**: cal_pedal 0 or 1
- **gives**: the first step, from where the pedal stands
- **touches**: c*
- **fails**: never
- calls: enter, v_adc

### cal_run

`void cal_run(uint8_t *ctx)`  (line 191)

- **needs**: 25 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: frame

### draw_reset

`static void draw_reset(void)`  (line 195)

- **needs**: from frame()
- **gives**: the choice, the question, the progress, the end
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, chip, clamp, head, hints, page, per_cent, round_box, text

### reset_event

`static int reset_event(uint8_t *ctx, const ev_t *e)`  (line 203)

- **needs**: from on_event()
- **gives**: nothing is reset before "Yes" was chosen and pressed; the volume is down meanwhile
- **touches**: rsel, rstate, the volume
- **fails**: while it works no key does anything
- calls: clamp, master_get, master_set, reset_start, screen_go

### reset_create

`int reset_create(uint8_t *ctx, void *arg)`  (line 211)

- **needs**: from screen_go()
- **gives**: the choice
- **touches**: rsel, rstate, ryes
- **fails**: never
- calls: enter

### reset_run

`void reset_run(uint8_t *ctx)`  (line 212)

- **needs**: 25 times a second
- **gives**: a step of the resetting each time, then drawn
- **touches**: see reset_step(), the volume
- **fails**: see reset_step()
- calls: frame, master_set, reset_step

### draw_drums

`static void draw_drums(void)`  (line 217)

- **needs**: from frame()
- **gives**: kinds, styles, tempo, volume
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, chip, clamp, cpy, dial, drum_genre, drum_get, drum_on, drum_style, drum_styles, hash, head, hnum, item_hash, page, round_box, text, text_right, to_knob, words

### drums_event

`static int drums_event(uint8_t *ctx, const ev_t *e)`  (line 225)

- **needs**: from on_event()
- **gives**: style, kind, tempo, volume, leaving
- **touches**: the settings
- **fails**: 1 for what it does not want
- calls: clamp, drum_bpm_set, drum_follow_set, drum_genre_set, drum_get, drum_style_set, drum_styles, drum_vol_set, faster, screen_go, wrap

### drums_create

`int drums_create(uint8_t *ctx, void *arg)`  (line 235)

- **needs**: from screen_go()
- **gives**: the drums' screen is on show
- **touches**: the shared parts of ui.c
- **fails**: never
- calls: enter

### drums_run

`void drums_run(uint8_t *ctx)`  (line 236)

- **needs**: 25 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: frame

### clock_text

`static void clock_text(char *to, int ms)`  (line 242)

- **needs**: 12 bytes at to
- **gives**: m:ss.t
- **touches**: to
- **fails**: never
- calls: num
- called by: draw_loop

### loop_max

`static void loop_max(const loop_t *l, char *to)`  (line 243)

- **needs**: 8 bytes at to
- **gives**: the longest loop in seconds as the settings are
- **touches**: to
- **fails**: never
- calls: cpy, num
- called by: draw_loop, loop_item

### loop_item

`static void loop_item(int i, item_t *t)`  (line 244)

- **needs**: i 0 to 2
- **gives**: what stands above that knob
- **touches**: the item t
- **fails**: never
- calls: cpy, dial, len, loop_get, loop_max, words, yes
- called by: draw_loop

### draw_loop

`static void draw_loop(void)`  (line 248)

- **needs**: from frame()
- **gives**: state, time, bar, settings, what each footswitch does now; empty and recording: how many seconds are left of how many, red under ten; else the loop's length of what fits
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, clamp, clock_text, cpy, drum_on, drum_tempo_now, fit, hash, hnum, item_hash, label, len, loop_armed, loop_back, loop_get, loop_half, loop_item, loop_layers, loop_length, loop_max, loop_ms, loop_pending, loop_state, num, page, patch_now, round_box, tempo_get, text, text_mid, text_right

### loop_lamps

`static void loop_lamps(void)`  (line 265)

- **needs**: once a frame
- **gives**: the lamps show state, tempo and drums, sent only when they change
- **touches**: the lamps, l*
- **fails**: never
- calls: drum_on, led, loop_armed, loop_pending, loop_state, tempo_get
- called by: loop_run

### loop_event

`static int loop_event(uint8_t *ctx, const ev_t *e)`  (line 271)

- **needs**: from on_event()
- **gives**: the eight switches and the knobs do what the screen says
- **touches**: the looper, the settings
- **fails**: 1 for what it does not want
- calls: clamp, drum_on, drum_on_set, faster, led, loop_arm, loop_armed, loop_auto_set, loop_back, loop_back_set, loop_do, loop_get, loop_half, loop_half_set, loop_long_set, loop_place_set, loop_play_vol, loop_rec_vol, loop_state, loop_step, loop_sync_set, patch_now, patch_select, screen_go, wrap

### loop_create

`int loop_create(uint8_t *ctx, void *arg)`  (line 295)

- **needs**: from screen_go()
- **gives**: the looper's screen, its lamps
- **touches**: l*, the lamps, ctx
- **fails**: never
- calls: enter, led

### loop_run

`void loop_run(uint8_t *ctx)`  (line 296)

- **needs**: 25 times a second
- **gives**: lamps and picture
- **touches**: see those
- **fails**: never
- calls: frame, loop_lamps

### msg_send

`static void msg_send(int pg9)`  (line 301)

- **needs**: pg9 0 to 8
- **gives**: its three messages are sent
- **touches**: the MIDI outputs
- **fails**: those with channel 0 are left out
- calls: midi_msg, midi_send
- called by: midi_event

### draw_midi

`static void draw_midi(void)`  (line 302)

- **needs**: from frame()
- **gives**: the page's three messages
- **touches**: the frame buffer
- **fails**: never
- calls: cell, chip, cpy, head, hints, hnum, midi_msg, num, page, round_box, text, to_knob

### midi_leave

`static int midi_leave(void)`  (line 312)

- **needs**: nothing
- **gives**: the screen before is on show; 0
- **touches**: the screen
- **fails**: home when that was saving
- calls: screen_back, screen_before, screen_go
- called by: midi_event

### midi_event

`static int midi_event(uint8_t *ctx, const ev_t *e)`  (line 313)

- **needs**: from on_event()
- **gives**: pages, messages, their values; a switch sends its three, the treadle those of page 9
- **touches**: the settings, the outputs
- **fails**: 1 for what it does not want
- calls: clamp, exp_place, faster, midi_leave, midi_msg, midi_msg_set, midi_send, msg_send, wrap

### midi_create

`int midi_create(uint8_t *ctx, void *arg)`  (line 326)

- **needs**: from screen_go()
- **gives**: the first page, all lamps in one color
- **touches**: mpage, mmsg, mexp, lamps, ctx
- **fails**: never
- calls: enter, led

### midi_exit

`int midi_exit(uint8_t *ctx)`  (line 327)

- **needs**: nothing
- **gives**: the treadle's knobs stand where it is
- **touches**: see exp_apply()
- **fails**: never
- calls: exp_apply, leave

### midi_run

`void midi_run(uint8_t *ctx)`  (line 328)

- **needs**: 25 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: frame

### draw_start

`static void draw_start(void)`  (line 332)

- **needs**: from frame()
- **gives**: the start picture, blocks lighting up in turn
- **touches**: the frame buffer
- **fails**: never
- calls: cell, chip, page, text, text_right

### start_event

`static int start_event(uint8_t *ctx, const ev_t *e)`  (line 339)

- **needs**: from on_event()
- **gives**: the volume knob is remembered; SAVE and BACK held (1.5 s): the hardware check (check.c) instead of the home screen; all else does nothing
- **touches**: svol, the screen
- **fails**: never
- calls: screen_go

### start_create

`int start_create(uint8_t *ctx, void *arg)`  (line 340)

- **needs**: the first screen
- **gives**: events bound, the time begins
- **touches**: st0, svol, slit, binds
- **fails**: never
- calls: bind_all, enter, millis

### start_run

`void start_run(uint8_t *ctx)`  (line 341)

- **needs**: 30 times a second
- **gives**: drawn; home after 3.6 seconds
- **touches**: the screen
- **fails**: never
- calls: clamp, frame, millis, screen_go

### start_exit

`int start_exit(uint8_t *ctx)`  (line 343)

- **needs**: the first patch is loaded
- **gives**: pedals count from where they stand, the sound comes on at the knob's volume
- **touches**: see exp_start(), engine_set(), master_set()
- **fails**: never
- calls: engine_set, exp_start, leave, master_set
- called by: start_leave

### more_register

`static void more_register(void)`  (line 345)

- **needs**: from ui_register()
- **gives**: these screens have their places
- **touches**: the table of panel.c
- **fails**: never
- calls: screen_register
- called by: ui_register

## ui/start.c

### memcpy

`void *memcpy(void *d, const void *s, __SIZE_TYPE__ n)`  (line 8)

- **needs**: n bytes at both, not overlapping
- **gives**: d, n bytes copied, by words where both are aligned
- **touches**: n bytes at d
- **fails**: never
- calls: nothing of ours
- called by: common_binds, defaults, drum_get, editor_push, enter_, install, load, log_write, loop_get, midi_msg, midi_msg_set, old_layout, order_tell, patch_block and 11 more

### memset

`void *memset(void *d, int c, __SIZE_TYPE__ n)`  (line 11)

- **needs**: n bytes at d
- **gives**: d, all n bytes c
- **touches**: n bytes at d
- **fails**: never
- calls: nothing of ours
- called by: audio_start, data, defaults, frame, log_open, log_write, made, old_layout, panel_start, patch_empty, patch_from, record, scene_remove, scenes_pack and 3 more

## ui/ui.c

### cpy

`static char *cpy(char *d, const char *s)`  (line 38)

- **needs**: room at d for s and its zero
- **gives**: the text at d; where its zero stands, to write on
- **touches**: d
- **fails**: never; the room is not checked
- calls: nothing of ours
- called by: block_name, capture_name, channel, db_text, decibel, dial, draw_check, draw_drums, draw_edit, draw_feet, draw_geq, draw_home, draw_loop, draw_midi and 29 more

### num

`static char *num(char *d, int v)`  (line 39)

- **needs**: 12 bytes at d
- **gives**: v in digits; where the zero stands
- **touches**: d
- **fails**: the smallest int of all comes out wrong
- calls: nothing of ours
- called by: capture_name, channel, clock_text, db_text, dial, draw_check, draw_loop, draw_midi, draw_setup, draw_tuner, empty_switch, foot, head_right, item and 8 more

### len

`static int len(const char *s)`  (line 40)

- **needs**: s ends with a zero
- **gives**: its length in bytes
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: bank_read, decibel, draw_check, draw_loop, draw_setup, item, item_draw, loop_item

### hash

`static uint32_t hash(uint32_t h, const char *s)`  (line 41)

- **needs**: h what came before
- **gives**: a number that changes with the text
- **touches**: nothing
- **fails**: two texts may give the same: a part of the picture would then stay as it was
- calls: nothing of ours
- called by: card, draw_bank, draw_drums, draw_edit, draw_feet, draw_geq, draw_home, draw_list, draw_loop, draw_move, draw_save, draw_setup, draw_tuner, fact and 8 more

### hnum

`static uint32_t hnum(uint32_t h, int v)`  (line 42)

- **needs**: h what came before
- **gives**: a number that changes with v
- **touches**: nothing
- **fails**: as hash()
- calls: nothing of ours
- called by: card, draw_bank, draw_drums, draw_edit, draw_feet, draw_geq, draw_home, draw_list, draw_loop, draw_midi, draw_move, draw_save, draw_tuner, feet and 6 more

### plain

`static const char *plain(const char *n)`  (line 43)

- **needs**: s ends with a zero
- **gives**: the name without its "Open "
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: ctl, fx_title, now_title

### label

`static char *label(char *d, int p)`  (line 44)

- **needs**: 5 bytes at d; p 0 to 255
- **gives**: "01-A" to "64-D"; where the zero stands
- **touches**: d
- **fails**: never
- calls: nothing of ours
- called by: draw_edit, draw_home, draw_loop, draw_save

### clamp

`static int clamp(int v, int a, int b)`  (line 45)

- **needs**: nothing
- **gives**: v, not below a and not above b
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: check_event, draw_cal, draw_drums, draw_feet, draw_geq, draw_list, draw_loop, draw_reset, draw_setup, draw_tuner, drums_event, edit_event, feet_event, loop_event and 17 more

### iabs

`static int iabs(int v)`  (line 46)

- **needs**: nothing
- **gives**: v without its sign
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: check_event, db_text, draw_tuner, edit_event, faster, geq_turns, home_event, item_draw, save_event, turn, turn_quick

### wrap

`static int wrap(int v, int n)`  (line 47)

- **needs**: n above 0
- **gives**: v within 0 to n - 1, going round
- **touches**: nothing
- **fails**: divides by zero for n 0
- calls: nothing of ours
- called by: bank_step, draw_save, drums_event, edit_event, foot_step, geq_event, go, home_event, loop_event, midi_event, save_event, setup_event, tuner_event

### cell

`static int cell(int id, uint32_t h)`  (line 51)

- **needs**: id 0 to 63; from within frame()
- **gives**: while looking: notes whether something changed, 0; while drawing: 1 when this part has to be drawn into this buffer
- **touches**: H, dirty
- **fails**: never
- calls: nothing of ours
- called by: card, draw_bank, draw_boot, draw_cal, draw_check, draw_drums, draw_edit, draw_feet, draw_geq, draw_home, draw_list, draw_loop, draw_midi, draw_move and 17 more

### page

`static void page(int what)`  (line 52)

- **needs**: what: which layout is on show
- **gives**: the whole buffer is cleared once when the layout or the colors change
- **touches**: H, the frame buffer
- **fails**: never
- calls: box, cell
- called by: draw_bank, draw_boot, draw_cal, draw_check, draw_drums, draw_edit, draw_feet, draw_geq, draw_home, draw_list, draw_loop, draw_midi, draw_move, draw_over and 5 more

### frame

`static void frame(void (*draw)(void))`  (line 53)

- **needs**: draw asks cell() before each part and draws only then
- **gives**: when anything changed the buffer that is not on show is brought up to date and shown
- **touches**: the back buffer, back, shown
- **fails**: nothing is drawn when nothing changed
- calls: lcd_show, scheme_get
- called by: bank_run, boot_run, cal_run, check_run, drums_run, edit_run, editor_poll, feet_run, geq_run, home_run, loop_run, midi_run, move_run, over_run and 5 more

### toast

`static void toast(const char *a, const char *b)`  (line 60)

- **needs**: texts below 24 bytes with the zero
- **gives**: the message stands at the top for 1.8 seconds
- **touches**: tt, tv, tend, ton
- **fails**: never; the length is not checked
- calls: cpy, millis
- called by: amp_event, empty_switch, home_event, tick

### about

`static const about_t *about(int slot, int v)`  (line 63)

- **needs**: nothing
- **gives**: what we know of effect v of the block: cost, full name, lists
- **touches**: nothing
- **fails**: 0 when it is not in the table
- calls: fx_id
- called by: cost_now, draw_list, draw_over, fx_title, in_words, list_fill, now_title, path_late, sim_cost, turn, value

### fx_title

`static void fx_title(int slot, int v, char *to)`  (line 67)

- **needs**: 48 bytes at to
- **gives**: its full name, without "Open "
- **touches**: to
- **fails**: never
- calls: about, cpy, fx_name, plain
- called by: draw_list, list_sort, now_title, value

### cost_now

`static int cost_now(int s)`  (line 70)

- **needs**: nothing
- **gives**: percent of the processor the effect in block s takes; 35 for an A2 capture
- **touches**: nothing
- **fails**: 0 for an effect we do not know
- calls: about, cap_data, fx_now, is_nam, knob_get
- called by: draw_edit, draw_list, over_cost

### capture_name

`static void capture_name(int i, char *to)`  (line 73)

- **needs**: 40 bytes at to; i from 1
- **gives**: the capture's name with its number, read again once a second at the most
- **touches**: to, its own memory
- **fails**: "Empty place", "Not converted" or "Missing"
- calls: cap_data, cap_name, cpy, millis, num
- called by: value

### is_nam

`static int is_nam(int slot)`  (line 83)

- **needs**: nothing
- **gives**: 1 when the block holds the amplifier Open NAM
- **touches**: nothing
- **fails**: never
- calls: fx_id, fx_now
- called by: cost_now, in_words, now_title, value

### value

`static void value(int slot, int k, char *to)`  (line 84)

- **needs**: 24 bytes at to
- **gives**: knob k's value in words, a capture's or cabinet's name, or a number with its unit
- **touches**: to
- **fails**: never
- calls: about, capture_name, clamp, cpy, fx_now, fx_title, is_nam, knob_get, knob_text
- called by: amp_event, item_knob, now_title

### in_words

`static int in_words(int slot, int k)`  (line 94)

- **needs**: nothing
- **gives**: 1 when the knob shows words, not a ring
- **touches**: nothing
- **fails**: 0 without that knob
- calls: about, fx_now, is_nam
- called by: item_knob, knob_words, now_title, turn

### now_title

`static const char *now_title(int slot, char *to)`  (line 95)

- **needs**: 40 bytes at to
- **gives**: what the block holds, by the name that tells most: an amplifier's voice or capture, else the effect; the answer is the smaller word beside it
- **touches**: to
- **fails**: never; an empty word for an effect we do not know
- calls: about, fx_now, fx_title, in_words, is_nam, plain, value
- called by: draw_edit, draw_move, draw_over, foot, home_event

### cpu_step

`static void cpu_step(void)`  (line 99)

- **needs**: once a frame
- **gives**: the load on show follows slowly, a jump up at once
- **touches**: cpu_avg
- **fails**: figures that make no sense are left out
- calls: cpu_now
- called by: tick

### cpu

`static int cpu(void)`  (line 100)

- **needs**: nothing
- **gives**: the load in percent, steady between two numbers
- **touches**: its own memory
- **fails**: never
- calls: nothing of ours
- called by: cpu_max_step, draw_edit, draw_list, head_right

### item_knob

`static void item_knob(item_t *t, int slot, int k)`  (line 104)

- **needs**: room at t
- **gives**: name, value and ring of knob k; own: the scene it belongs to, plus 1
- **touches**: t
- **fails**: kind 0: nothing to show
- calls: in_words, knob_count, knob_get, knob_max, knob_min, knob_name, scene_knob, scene_now, value
- called by: item, item_quick

### item_hash

`static uint32_t item_hash(const item_t *t, uint32_t h)`  (line 109)

- **needs**: nothing
- **gives**: a number that changes with everything the item shows
- **touches**: nothing
- **fails**: as hash()
- calls: hash, hnum
- called by: draw_drums, draw_home, draw_loop, item_draw

### closes

`static int closes(const ev_t *e)`  (line 116)

- **needs**: nothing
- **gives**: 1 when that switch at the jack opened this screen
- **touches**: nothing
- **fails**: never
- calls: exp2_foot_function, jack_mode
- called by: on_event

### on_event

`static int on_event(uint8_t *ctx, const ev_t *e)`  (line 120)

- **needs**: from ui_poll()
- **gives**: the event reaches the screen on show; 0 when it is done with; the letting go of the press that opened the screen does nothing
- **touches**: what the screen does
- **fails**: 1: the layer below gets it
- calls: amp_event, closes, screen_go

### bind

`static void bind(int type, int idx, int act)`  (line 127)

- **needs**: room in binds (128)
- **gives**: that event is ours
- **touches**: binds, nbinds
- **fails**: not checked: bind_all() uses 121
- calls: nothing of ours
- called by: bind_all

### bind_all

`static void bind_all(void)`  (line 128)

- **needs**: once at start
- **gives**: the list of events every screen takes
- **touches**: binds, nbinds
- **fails**: never
- calls: bind
- called by: start_create

### enter

`static void enter(handler_t h, int hz)`  (line 135)

- **needs**: from a screen's make
- **gives**: h hears events, the picture is drawn anew, hz rounds a second
- **touches**: screen_event, pressed, H
- **fails**: never
- calls: screen_binds, screen_rate
- called by: bank_create, boot_create, cal_create, check_create, drums_create, edit_create, feet_create, geq_create, home_create, loop_create, midi_create, move_create, over_create, reset_create and 4 more

### leave

`static int leave(void)`  (line 139)

- **needs**: from a screen's leave
- **gives**: 0; nothing is left to clear up
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: any_exit, check_exit, feet_exit, midi_exit, move_exit, over_exit, screen_go, start_exit, tuner_exit

### amp_event

`static int amp_event(const ev_t *e, int *slot, int *k)`  (line 142)

- **needs**: e a knob of the amplifier, idx 1 to 6
- **gives**: that amplifier knob stands where the knob does, shown at the top; 1, with block and knob
- **touches**: the knob, slot, k
- **fails**: 0 when the amplifier has no such knob
- calls: amp_knob, knob_name, knob_part, toast, value
- called by: edit_event, home_event, on_event

### turn_quick

`static void turn_quick(int n, int v)`  (line 146)

- **needs**: n 0 to 2
- **gives**: what the quick knob is for has moved, further when turned fast
- **touches**: see vol_set(), tempo_set(), knob_turn()
- **fails**: nothing when it is not used
- calls: clamp, iabs, knob_turn, quick_knob, quick_slot, tempo_get, tempo_set, vol_get, vol_set
- called by: home_event, turn

### item_quick

`static void item_quick(item_t *t, int n)`  (line 150)

- **needs**: room at t
- **gives**: what it shows; 8 more in kind when its block is off
- **touches**: t
- **fails**: "Not used"
- calls: cpy, item_knob, num, quick_knob, quick_slot, slot_on, tempo_get, vol_get
- called by: draw_home, item

### fit

`static const font_t *fit(const char *s, int w, const font_t *const *f, int n)`  (line 157)

- **needs**: n fonts, largest first
- **gives**: the largest in which s fits into w
- **touches**: nothing
- **fails**: the last one when none does
- calls: width
- called by: card, draw_bank, draw_edit, draw_geq, draw_home, draw_list, draw_loop, item_draw, toast_draw

### chip

`static void chip(int x, int y, int w, int h, const font_t *f, const char *s, uint32_t c, uint32_t ink)`  (line 158)

- **needs**: w at least 8
- **gives**: a colored tab with its word in the middle
- **touches**: the frame buffer
- **fails**: never
- calls: round_box, text_mid
- called by: draw_drums, draw_edit, draw_feet, draw_home, draw_list, draw_midi, draw_move, draw_over, draw_reset, draw_save, draw_setup, draw_start, draw_tuner, feet and 5 more

### toast_draw

`static void toast_draw(int x, int y, int w, int h)`  (line 159)

- **needs**: the box on the screen
- **gives**: the message, as large as fits
- **touches**: the frame buffer
- **fails**: never
- calls: box, fit, text, width
- called by: draw_edit, draw_home

### arrow

`static void arrow(int x, int y, int up, uint32_t c)`  (line 160)

- **needs**: on the screen
- **gives**: an arrow 13 x 12, its tip at x
- **touches**: the frame buffer
- **fails**: never
- calls: box
- called by: card, loop_show

### aside

`static void aside(int x, int y, int right, uint32_t c)`  (line 161)

- **needs**: on the screen
- **gives**: a small mark: there is more on this side
- **touches**: the frame buffer
- **fails**: never
- calls: box
- called by: draw_setup

### to_knob

`static void to_knob(int i, uint32_t c)`  (line 164)

- **needs**: i 0 to 2
- **gives**: the mark at the lower edge that points to knob i
- **touches**: the frame buffer
- **fails**: never
- calls: box
- called by: card, draw_drums, draw_feet, draw_geq, draw_midi, draw_tuner, item_draw

### per_cent

`static char *per_cent(char *d, int v)`  (line 165)

- **needs**: 8 bytes at d
- **gives**: "35 %"; where the zero stands
- **touches**: d
- **fails**: never
- calls: cpy, num
- called by: draw_edit, draw_list, draw_over, draw_reset

### cpu_ink

`static uint32_t cpu_ink(int v)`  (line 166)

- **needs**: nothing
- **gives**: red from 95, orange from 85, else the second color
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_edit, draw_list, head_right

### bank_read

`static void bank_read(int b)`  (line 170)

- **needs**: b 0 to 63
- **gives**: bank_names holds its four patches
- **touches**: bank_names, bank_of; reads the flash only for another bank
- **fails**: never
- calls: len, patch_name_of
- called by: draw_bank, foot

### foot

`static int foot(int n, char *to)`  (line 172)

- **needs**: n 0 to 7, 40 bytes at to
- **gives**: what the footswitch does, in a word or two; 1 lit, 0 not, 2 neither; its color in hue
- **touches**: to, hue
- **fails**: an empty text without a function
- calls: bank_read, cpy, ctrl_has, ctrl_lit, drum_on, exp1_page, foot_function, loop_is_on, now_title, num, patch_now, scene_name, scene_now, slot_none
- called by: bound, exp1_page_set, exp_knob, exp_max, exp_max_turn, exp_min, exp_min_turn, exp_page_apply, exp_set, exp_slot, feet, scene_set

### feet

`static void feet(int id, int y, int h, const font_t *f)`  (line 191)

- **needs**: the box on the screen
- **gives**: the eight footswitches as tabs, lit as their lamps
- **touches**: the frame buffer
- **fails**: never
- calls: cell, chip, foot, hash, hnum, width
- called by: act_event, draw_home

### to_db

`static float to_db(float v)`  (line 204)

- **needs**: v 0 or more
- **gives**: its decibels, exact to 0.05
- **touches**: nothing
- **fails**: -100 for silence
- calls: nothing of ours
- called by: meter_step

### meter_step

`static void meter_step(void)`  (line 207)

- **needs**: once a frame
- **gives**: bar, line and peak of both meters go on: up at once, down 24 dB a second after three; the highest since the patch came up; OVER for three seconds
- **touches**: vu, m_was; takes the levels from the audio's side
- **fails**: never
- calls: input_take, level_take, millis, over_take, patch_now, to_db
- called by: home_run

### zone

`static uint32_t zone(float db, int lit)`  (line 215)

- **needs**: nothing
- **gives**: the bar's color at that height, lit or not
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: meter_draw

### tenths

`static int tenths(float v)`  (line 216)

- **needs**: nothing
- **gives**: tenths of a decibel, 9.9 at the most
- **touches**: nothing
- **fails**: -999 for silence
- calls: nothing of ours
- called by: meter_draw

### db_text

`static void db_text(char *a, int n)`  (line 217)

- **needs**: 8 bytes at a
- **gives**: the number with its sign
- **touches**: the text at a
- **fails**: a dash for silence
- calls: cpy, iabs, num
- called by: meter_draw

### meter_draw

`static void meter_draw(int id, int out)`  (line 218)

- **needs**: four cells from id on; out 0 or 1
- **gives**: the input's meter at the left edge or, its mirror image, the output's at the right one: highest, scale, bar with peak line, number
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, clamp, cpy, db_text, hnum, num, round_box, tenths, text, text_mid, text_right, zone
- called by: draw_home

### drum_tempo_now

`static int drum_tempo_now(void)`  (line 235)

- **needs**: nothing
- **gives**: the drums' tempo
- **touches**: nothing
- **fails**: never
- calls: drum_get
- called by: draw_loop, head_right

### cpu_max_step

`static void cpu_max_step(void)`  (line 237)

- **needs**: once a frame
- **gives**: the most a block took since this patch came up (its first half second left out), and since power-on
- **touches**: cpu_max, cpu_all
- **fails**: never
- calls: cpu, cpu_top, millis, patch_now
- called by: tick

### before

`static int before(int x, int y, const char *s, uint32_t ink)`  (line 238)

- **needs**: nothing
- **gives**: writes s so that it ends at x; where it begins
- **touches**: the frame buffer
- **fails**: never
- calls: text_right, width
- called by: head_right

### outside

`static void outside(char *to, int brief)`  (line 240)

- **needs**: 80 bytes at to
- **gives**: what the EXP 2 jack is set for; brief: fewer words
- **touches**: to
- **fails**: never
- calls: cpy, exp2_foot_function, exp_knob, exp_slot, foot_name, jack_mode, knob_name, num
- called by: head_right

### path_late

`int path_late(void)`  (line 246)

- **needs**: nothing
- **gives**: delay from guitar to outputs in tenths of a ms: converters, blocks and what the effects that are on hold back
- **touches**: nothing
- **fails**: effects we do not know count as 0
- calls: about, fx_now, knob_get, loop_mode, slot_none, slot_on
- called by: head_right

### head_right

`static void head_right(int id, int x, int y)`  (line 249)

- **needs**: three cells from id, and id + 32
- **gives**: tempos, load, jack and delay at the upper right
- **touches**: the frame buffer
- **fails**: never
- calls: before, box, cell, cpu, cpu_ink, cpy, drum_tempo_now, hash, hnum, num, outside, path_late, tempo_get, text, text_right, width
- called by: draw_home

### loop_word

`static const char *loop_word(void)`  (line 255)

- **needs**: nothing
- **gives**: Off, Series or Parallel
- **touches**: nothing
- **fails**: never
- calls: loop_mode
- called by: draw_move, item, loop_show

### loop_show

`static void loop_show(int id, int y)`  (line 256)

- **needs**: 14 rows free from y on
- **gives**: arrows where the FX loop leaves and comes back
- **touches**: the frame buffer
- **fails**: never
- calls: arrow, box, cell, cpy, loop_mode, loop_pos, loop_word, text, width
- called by: draw_home, draw_move

### loop_turn

`static void loop_turn(int which, int d)`  (line 262)

- **needs**: which 0 send, 1 return
- **gives**: that end one place on; the other is pushed along
- **touches**: see loop_pos_set()
- **fails**: held at the ends of the chain
- calls: clamp, loop_pos, loop_pos_set
- called by: move_event, turn

### loop_mode_turn

`static void loop_mode_turn(int d)`  (line 265)

- **needs**: d 1 or -1
- **gives**: off, parallel, series in turn
- **touches**: see loop_mode_set()
- **fails**: held at the ends
- calls: clamp, loop_mode, loop_mode_set
- called by: move_event, turn

### patch_title

`static void patch_title(char *n)`  (line 266)

- **needs**: 48 bytes at n
- **gives**: the patch's name without spaces at its end
- **touches**: the text at n
- **fails**: never
- calls: cpy, patch_name
- called by: draw_edit, draw_home

### scene_hash

`static uint32_t scene_hash(uint32_t h)`  (line 267)

- **needs**: nothing
- **gives**: h, changed by the scene when there are several
- **touches**: nothing
- **fails**: as hash()
- calls: hash, hnum, scene_many, scene_name, scene_now
- called by: draw_home

### scene_chip

`static int scene_chip(int e, int y, int h)`  (line 268)

- **needs**: nothing
- **gives**: the scene's tab, ending at e; where it begins
- **touches**: the frame buffer
- **fails**: e and nothing drawn with one scene
- calls: chip, scene_many, scene_name, scene_now, width
- called by: draw_home

### draw_home

`static void draw_home(void)`  (line 271)

- **needs**: from frame()
- **gives**: the overview, or the stage view when that is chosen
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, chain_at, chip, cpy, feet, fit, hash, head_right, hnum, item_hash, item_quick, label, loop_show, meter_draw, page, patch_changed, patch_name_of, patch_now, patch_title, ring, round_box, scene_chip, scene_hash, slot_none, slot_on, text, toast_draw, view_get

### empty_switch

`static void empty_switch(void)`  (line 296)

- **needs**: once a frame
- **gives**: a press on a CTRL without an effect is explained at the top
- **touches**: its own memory, the message
- **fails**: never
- calls: cpy, ctrl_has, ctrl_on, num, patch_now, slot_none, toast
- called by: tick

### tick

`static void tick(void)`  (line 301)

- **needs**: once a frame
- **gives**: load, message and small hints go on
- **touches**: what those touch
- **fails**: never
- calls: cpu_max_step, cpu_step, drum_on, empty_switch, millis, scene_full, toast
- called by: edit_run, home_run, system_

### home_event

`static int home_event(uint8_t *ctx, const ev_t *e)`  (line 302)

- **needs**: from on_event()
- **gives**: turns: patch and quick knobs; hold a block's key: on or off; PARA: edit, held: move; BACK: the other view
- **touches**: see those
- **fails**: 1 for what it does not want
- calls: amp_event, iabs, now_title, patch_now, patch_select, screen_go, slot_on, slot_set, toast, turn_quick, view_get, view_set, wrap

### home_create

`int home_create(uint8_t *ctx, void *arg)`  (line 310)

- **needs**: from screen_go()
- **gives**: home is on show
- **touches**: the shared parts of ui.c
- **fails**: never
- calls: enter

### home_run

`void home_run(uint8_t *ctx)`  (line 311)

- **needs**: 25 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: frame, meter_step, patch_changed, tick

### slot_here

`static int slot_here(void)`  (line 319)

- **needs**: nothing
- **gives**: the block being edited, -1 for the patch's own page
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: draw_edit, draw_list, edit_event, item, list_fill, pages, turn

### pages

`static int pages(void)`  (line 320)

- **needs**: nothing
- **gives**: how many pages of three it has
- **touches**: nothing
- **fails**: at least 1
- calls: knob_count, slot_here
- called by: draw_edit, edit_create, follow, go

### words

`static void words(item_t *t, const char *n, const char *v)`  (line 321)

- **needs**: texts below 24 bytes
- **gives**: t shows a word
- **touches**: the item t
- **fails**: never; lengths not checked
- calls: cpy
- called by: channel, draw_drums, item, loop_item, setup_item, yes

### dial

`static void dial(item_t *t, const char *n, int v, int lo, int hi)`  (line 322)

- **needs**: hi above lo
- **gives**: t shows a ring and a number; from the middle when lo is below 0
- **touches**: the item t
- **fails**: never
- calls: cpy, num
- called by: decibel, draw_drums, item, loop_item, setup_item

### block_name

`static void block_name(int s, char *to)`  (line 323)

- **needs**: 16 bytes at to
- **gives**: the name of a block, the volume or the tempo
- **touches**: to
- **fails**: "None" for less than 0
- calls: cpy
- called by: item

### param_name

`static void param_name(int s, int k, char *to)`  (line 324)

- **needs**: 24 bytes at to
- **gives**: the knob's name
- **touches**: to
- **fails**: a dash without that knob
- calls: cpy, knob_count, knob_name
- called by: item

### short_num

`static void short_num(char *to, float v)`  (line 325)

- **needs**: 12 bytes at to
- **gives**: v with one digit behind the point where it is not 0
- **touches**: to
- **fails**: never
- calls: num
- called by: item

### loop_place

`static void loop_place(int p, char *to)`  (line 326)

- **needs**: 16 bytes at to
- **gives**: "Before DLY" or "At the end"
- **touches**: to
- **fails**: never
- calls: chain_at, cpy
- called by: draw_move, item, loop_place_set, settings_apply

### ctrl_of

`static int ctrl_of(int f)`  (line 327)

- **needs**: nothing
- **gives**: which CTRL a footswitch function is
- **touches**: nothing
- **fails**: -1 for others
- calls: nothing of ours
- called by: edit_event, foot_of

### foot_of

`static int foot_of(int c)`  (line 328)

- **needs**: nothing
- **gives**: on which footswitch CTRL c lies: twice its number, plus 1 when held
- **touches**: nothing
- **fails**: -1 when on none
- calls: ctrl_of, foot_function
- called by: draw_edit, item

### item

`static void item(int i, item_t *t)`  (line 329)

- **needs**: i 0 to 2, room at t
- **gives**: what stands above that knob on the page that is open
- **touches**: t
- **fails**: kind 0: nothing
- calls: block_name, cpy, ctrl_has, dial, exp_knob, exp_max, exp_min, exp_slot, foot_of, item_knob, item_quick, knob_max, knob_min, len, loop_level, loop_place, loop_pos, loop_word, num, pan_get, param_name, quick_knob, quick_slot, scene_all, scene_knob, scene_many, scene_name, scene_now, scene_owns, short_num, slot_here, tempo_get, vol_get, words
- called by: draw_edit, t_val

### step_block

`static int step_block(int s, int d, int extra)`  (line 344)

- **needs**: nothing
- **gives**: the next block in the list, None and, with extra, volume and tempo too
- **touches**: nothing
- **fails**: goes round at the ends
- calls: nothing of ours
- called by: turn

### turn

`static void turn(int i, int v)`  (line 347)

- **needs**: i 0 to 2
- **gives**: what the page shows there has moved by v clicks
- **touches**: see the setting's function
- **fails**: nothing where there is nothing
- calls: about, clamp, ctrl_has_set, exp_knob, exp_max_turn, exp_min_turn, exp_set, exp_slot, fx_now, iabs, in_words, knob_count, knob_turn, loop_level, loop_level_set, loop_mode_turn, loop_turn, pan_get, pan_set, quick_knob, quick_set, quick_slot, scene_all_set, scene_now, scene_set, slot_here, step_block, tempo_get, tempo_set, turn_quick, vol_get, vol_set
- called by: edit_event

### groups

`static int groups(int s)`  (line 363)

- **needs**: nothing
- **gives**: how many groups the block's list has
- **touches**: nothing
- **fails**: 0: one list
- calls: nothing of ours
- called by: draw_list, edit_event

### small

`static int small(int c)`  (line 364)

- **needs**: nothing
- **gives**: a letter A to Z as a small one, all else as it is
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: sooner

### sooner

`static int sooner(const char *a, const char *b)`  (line 365)

- **needs**: two texts that end
- **gives**: 1 if a stands before b, capitals and small letters alike
- **touches**: nothing
- **fails**: never
- calls: small
- called by: list_sort

### list_sort

`static void list_sort(int s)`  (line 366)

- **needs**: lidx holds ln effects of block s in their order in the image
- **gives**: lidx by name; None first, the user's own cabinets last in the order of their places
- **touches**: lidx, its own keys
- **fails**: names alike in 19 letters keep the image's order
- calls: cpy, fx_title, sooner
- called by: list_fill

### list_fill

`static void list_fill(void)`  (line 370)

- **needs**: the block has effects
- **gives**: lidx holds those of the group by name, lsel the one in use
- **touches**: lidx, ln, lsel, ltop
- **fails**: at most 255; an empty group leaves ln 0
- calls: about, fx_count, fx_now, list_sort, slot_here
- called by: edit_event, list_open

### list_open

`static void list_open(void)`  (line 376)

- **needs**: nothing
- **gives**: the list is on show with all effects
- **touches**: listing and what list_fill() touches
- **fails**: never
- calls: list_fill
- called by: edit_event

### draw_list

`static void draw_list(void)`  (line 377)

- **needs**: from frame()
- **gives**: five effects, their cost, and what the processor would have to do with the one chosen
- **touches**: the frame buffer, ltop
- **fails**: never
- calls: about, box, cell, chip, clamp, cost_now, cpu, cpu_ink, fit, fx_category, fx_now, fx_title, groups, hash, hnum, page, per_cent, round_box, slot_here, slot_on, text, text_right
- called by: draw_edit

### item_draw

`static void item_draw(int id, int i, const item_t *t, int on)`  (line 396)

- **needs**: i 0 to 2
- **gives**: one of the three values, a ring or a card, above its knob
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, chip, cpy, fit, hnum, iabs, item_hash, len, ring, round_box, text, text_mid, to_knob
- called by: draw_edit, draw_setup

### tabs_draw

`static void tabs_draw(int id, int y, char (*t)[24], int n, int cur)`  (line 404)

- **needs**: n up to 10 names
- **gives**: the pages, the open one lit
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, chip, clamp, hash, hnum, width
- called by: draw_edit, draw_geq

### t_val

`static const char *t_val(int i)`  (line 409)

- **needs**: i 0 to 2
- **gives**: the text of that value; good until the next call
- **touches**: its own memory
- **fails**: never
- calls: item
- called by: draw_edit

### draw_edit

`static void draw_edit(void)`  (line 410)

- **needs**: from frame()
- **gives**: the block's page, the patch's page, or the list
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, chain_at, chip, cost_now, cpu, cpu_ink, cpy, ctrl_has, draw_list, fit, foot_of, fx_category, fx_now, hash, hnum, item, item_draw, knob_name, label, now_title, page, pages, patch_now, patch_title, per_cent, slot_here, slot_none, slot_on, t_val, tabs_draw, text, text_mid, text_right, toast_draw

### go

`static void go(int d)`  (line 431)

- **needs**: d 1 or -1
- **gives**: a page on, and from the last into the next block
- **touches**: pg, pos, here
- **fails**: never
- calls: chain_at, pages, wrap
- called by: chain_move, data, edit_event, engine_set, fx_select, input_type_set, loop_pos_set, one_setting, patch_select, record

### find

`static int find(int slot)`  (line 434)

- **needs**: nothing
- **gives**: the block's place in the chain plus 1
- **touches**: nothing
- **fails**: 1 when it is not there
- calls: chain_at
- called by: edit_event, follow, proc, ui_poll

### follow

`static void follow(void)`  (line 435)

- **needs**: before each event and frame
- **gives**: the same block stays open when another patch has it elsewhere
- **touches**: pos, pg
- **fails**: never
- calls: chain_at, find, pages
- called by: edit_event, edit_run

### edit_event

`static int edit_event(uint8_t *ctx, const ev_t *e)`  (line 436)

- **needs**: from on_event()
- **gives**: pages, values, on and off, the list, moving, leaving
- **touches**: see those
- **fails**: 1 for what it does not want
- calls: amp_event, clamp, ctrl_of, find, follow, foot_function, fx_now, fx_select, go, groups, iabs, list_fill, list_open, screen_go, slot_here, slot_on, slot_set, turn, wrap

### edit_create

`int edit_create(uint8_t *ctx, void *arg)`  (line 457)

- **needs**: arg 0, or {1, x, place}
- **gives**: that place is open, or the last one
- **touches**: pos, pg, here, listing
- **fails**: a place that is not there gives the first block
- calls: chain_at, enter, pages

### edit_run

`void edit_run(uint8_t *ctx)`  (line 460)

- **needs**: 30 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: follow, frame, tick

### card

`static void card(int id, int i, const char *n, const char *v, uint32_t mark, uint32_t c)`  (line 464)

- **needs**: i 0 to 2
- **gives**: a low card above knob i
- **touches**: the frame buffer
- **fails**: never
- calls: arrow, cell, fit, hash, hnum, round_box, text, to_knob
- called by: draw_move

### draw_move

`static void draw_move(void)`  (line 468)

- **needs**: from frame()
- **gives**: the chain, the block chosen or lifted, the FX loop
- **touches**: the frame buffer
- **fails**: never
- calls: box, card, cell, chain_at, chip, hash, hnum, loop_mode, loop_place, loop_pos, loop_show, loop_word, now_title, page, slot_none, slot_on, text, text_right

### to_edit

`static void to_edit(int place)`  (line 480)

- **needs**: place 0 to 11
- **gives**: that place is open for editing
- **touches**: the screen
- **fails**: never
- calls: screen_go
- called by: move_event

### move_event

`static int move_event(uint8_t *ctx, const ev_t *e)`  (line 481)

- **needs**: from on_event()
- **gives**: choosing, lifting, moving, putting down or back; the FX loop's ends and kind
- **touches**: the chain, cur, carry, origin
- **fails**: 1 for what it does not want
- calls: chain_move, clamp, loop_mode_turn, loop_turn, slot_on, slot_set, to_edit

### move_create

`int move_create(uint8_t *ctx, void *arg)`  (line 492)

- **needs**: arg as edit_create()
- **gives**: the screen is on show; the sound is off when that is chosen
- **touches**: cur, carry, engine_was, the engine
- **fails**: never
- calls: engine_get, engine_set, enter, mute_moving

### move_exit

`int move_exit(uint8_t *ctx)`  (line 493)

- **needs**: move_create()
- **gives**: the sound is as it was
- **touches**: the engine
- **fails**: never
- calls: engine_set, leave

### move_run

`void move_run(uint8_t *ctx)`  (line 494)

- **needs**: 25 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: frame

### where

`static int where(char c)`  (line 499)

- **needs**: nothing
- **gives**: the letter's place in the list to choose from
- **touches**: nothing
- **fails**: 0 (the space) for others
- calls: nothing of ours
- called by: draw_save, name_start, save_event

### draw_save

`static void draw_save(void)`  (line 500)

- **needs**: from frame()
- **gives**: the place to save to, then the name
- **touches**: the frame buffer, pick; reads the flash when the place changes
- **fails**: never
- calls: box, cell, chip, cpy, hash, hnum, label, page, patch_name_of, patch_now, round_box, text, text_mid, text_right, where, wrap

### name_start

`static void name_start(void)`  (line 515)

- **needs**: nothing
- **gives**: the name can be changed, letters we do not offer are dashes
- **touches**: name, at, picking, naming
- **fails**: never
- calls: patch_name, where
- called by: save_event

### store

`static void store(void)`  (line 516)

- **needs**: a name was begun
- **gives**: the patch is saved in target under it, "Untitled" when it is empty; home is on show
- **touches**: the flash, the screen
- **fails**: see patch_save()
- calls: cpy, patch_save, screen_go
- called by: e_loop, save_event

### save_event

`static int save_event(uint8_t *ctx, const ev_t *e)`  (line 517)

- **needs**: from on_event()
- **gives**: place, name, saving, leaving; nothing else may change the patch meanwhile
- **touches**: target, name and what goes with it
- **fails**: 1 for the volume knob and MIDI
- calls: clamp, iabs, name_start, screen_go, store, where, wrap

### save_create

`int save_create(uint8_t *ctx, void *arg)`  (line 531)

- **needs**: from screen_go()
- **gives**: the place is the patch's own
- **touches**: target, naming
- **fails**: never
- calls: enter, patch_now

### save_run

`void save_run(uint8_t *ctx)`  (line 532)

- **needs**: 25 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: frame

### draw_bank

`static void draw_bank(void)`  (line 536)

- **needs**: from frame()
- **gives**: the bank and its four patches
- **touches**: the frame buffer
- **fails**: never
- calls: bank_read, box, cell, fit, hash, hnum, page, patch_now, round_box, text

### bank_step

`static void bank_step(int d)`  (line 542)

- **needs**: nothing
- **gives**: that many banks on, going round
- **touches**: bank
- **fails**: never
- calls: wrap
- called by: bank_create, bank_event

### bank_leave

`static int bank_leave(void)`  (line 543)

- **needs**: nothing
- **gives**: the screen before is on show, home when that was saving; 0
- **touches**: the screen
- **fails**: never
- calls: screen_back, screen_before, screen_go
- called by: bank_event

### bank_event

`static int bank_event(uint8_t *ctx, const ev_t *e)`  (line 544)

- **needs**: from on_event()
- **gives**: banks up and down, A to D load, leaving
- **touches**: bank, the patch
- **fails**: 1 for keys below the footswitches
- calls: bank_leave, bank_step, exp2_foot_function, patch_now, patch_select

### bank_create

`int bank_create(uint8_t *ctx, void *arg)`  (line 556)

- **needs**: ctx[0xd]: 0 one up, 1 one down, 2 stay
- **gives**: the bank on show, lamps set
- **touches**: bank, the lamps, ctx
- **fails**: never
- calls: bank_step, enter, led, patch_now

### bank_run

`void bank_run(uint8_t *ctx)`  (line 560)

- **needs**: 25 times a second
- **gives**: drawn
- **touches**: see frame()
- **fails**: never
- calls: frame

### note_name

`static void note_name(int m, char *to)`  (line 569)

- **needs**: 4 bytes at to; m 0 or more
- **gives**: the note's name
- **touches**: to
- **fails**: never
- calls: cpy
- called by: draw_tuner

### strobe_step

`static void strobe_step(void)`  (line 571)

- **needs**: once a frame
- **gives**: the bands have moved: right when sharp, left when flat, still in tune
- **touches**: slide, slide_at
- **fails**: nothing without a pitch
- calls: millis
- called by: tuner_run

### strobe_draw

`static void strobe_draw(int y, uint32_t c)`  (line 574)

- **needs**: rows y to y + 54 free
- **gives**: three rows of bands in c
- **touches**: the frame buffer
- **fails**: never
- calls: box
- called by: draw_tuner

### draw_tuner

`static void draw_tuner(void)`  (line 580)

- **needs**: from frame()
- **gives**: strings, note, how far off, needle or strobe, the three settings
- **touches**: the frame buffer
- **fails**: never
- calls: box, cell, chip, clamp, cpy, hash, hnum, iabs, note_name, num, page, round_box, strobe_draw, text, text_mid, text_right, to_knob, tuner_strobe, tuner_tuning

### t_leds

`static void t_leds(void)`  (line 594)

- **needs**: nothing
- **gives**: the lamp of the footswitch that changes the mode shows it
- **touches**: a lamp
- **fails**: sent only when it changes
- calls: led
- called by: tuner_run

### t_mode

`static void t_mode(int m)`  (line 595)

- **needs**: nothing
- **gives**: muted, effects off or playing; kept
- **touches**: the settings, the engine
- **fails**: held within 0 to 2
- calls: clamp, engine_set, tuner_mode_set
- called by: tuner_event

### t_ref

`static void t_ref(int d)`  (line 596)

- **needs**: nothing
- **gives**: the pitch of A moved by d Hz, 425 to 455
- **touches**: the settings
- **fails**: held at the ends
- calls: clamp, tuner_ref_set
- called by: tuner_event

### tuner_event

`static int tuner_event(uint8_t *ctx, const ev_t *e)`  (line 597)

- **needs**: from on_event()
- **gives**: mode, tuning, pitch, picture, leaving
- **touches**: the settings
- **fails**: 1 for what it does not want
- calls: clamp, screen_go, t_mode, t_ref, tuner_settings, tuner_strobe, tuner_strobe_set, tuner_tuning, tuner_tuning_set, wrap

### tuner_create

`int tuner_create(uint8_t *ctx, void *arg)`  (line 607)

- **needs**: from screen_go()
- **gives**: the tuner listens, the sound as its mode says
- **touches**: the tuner, the engine, lamps, ctx
- **fails**: never
- calls: engine_get, engine_set, enter, led, millis, tuner_mode_set, tuner_on, tuner_settings

### tuner_exit

`int tuner_exit(uint8_t *ctx)`  (line 611)

- **needs**: tuner_create()
- **gives**: the sound is as it was, the tuner off
- **touches**: the engine, the tuner
- **fails**: never
- calls: engine_set, leave, tuner_on

### tuner_run

`void tuner_run(uint8_t *ctx)`  (line 612)

- **needs**: 30 times a second
- **gives**: what it hears is on show; up to six readings may be missing without a gap in the picture
- **touches**: tn, cents, the frame buffer
- **fails**: never
- calls: frame, strobe_step, t_leds, tuner_fft_read, tuner_settings

### over_cost

`static int over_cost(int s)`  (line 621)

- **needs**: slot 0 to 10
- **gives**: the larger of the effect's usual cost and the dearest block seen, per cent
- **touches**: nothing
- **fails**: never
- calls: cost_now
- called by: draw_over

### draw_over

`static void draw_over(void)`  (line 622)

- **needs**: from frame(); high[]
- **gives**: what was switched off for want of time, if anything; the three effects that are on with the dearest single block, and its share of the time
- **touches**: the frame buffer
- **fails**: never
- calls: about, box, cell, chip, cpy, fx_now, now_title, over_cost, over_cut, page, per_cent, round_box, slot_on, text, text_right

### over_event

`static int over_event(uint8_t *ctx, const ev_t *e)`  (line 629)

- **needs**: from on_event()
- **gives**: any key opens the editing
- **touches**: the screen
- **fails**: 1 for pedals and knobs
- calls: screen_go

### over_create

`int over_create(uint8_t *ctx, void *arg)`  (line 630)

- **needs**: from screen_go()
- **gives**: the warning is on show, the footswitch lamps off, the peaks forgotten
- **touches**: lamps, ctx, high[], the peaks of peak_take()
- **fails**: never
- calls: enter, led, peak_take

### over_run

`void over_run(uint8_t *ctx)`  (line 631)

- **needs**: 10 times a second
- **gives**: the peaks so far, drawn when one has grown
- **touches**: high[], see frame()
- **fails**: never
- calls: frame, peak_take

### over_exit

`int over_exit(uint8_t *ctx)`  (line 632)

- **needs**: the screen is left
- **gives**: the panel has our screen's place back; what was switched off is not told again
- **touches**: cut_, see leave()
- **fails**: never
- calls: leave, over_seen

### any_exit

`int any_exit(uint8_t *ctx)`  (line 633)

- **needs**: nothing
- **gives**: 0
- **touches**: nothing
- **fails**: never
- calls: leave

### ui_register

`void ui_register(void)`  (line 637)

- **needs**: once at start
- **gives**: every screen has its place
- **touches**: the table of panel.c, what is remembered
- **fails**: never
- calls: check_register, more_register, screen_register
- called by: panel_start

### sim_cost

`int sim_cost(int slot)`  (line 643)

- **needs**: the PC's version only
- **gives**: the cost in the table
- **touches**: nothing
- **fails**: 0 for an effect we do not know
- calls: about, fx_now

## ui/fw.h

### level_take

`static inline float level_take(void)`  (line 34)

- **needs**: the PC's version
- **gives**: the level the simulator was given
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: meter_step

### over_take

`static inline int over_take(void)`  (line 34)

- **needs**: the PC's version
- **gives**: 1 when that level is over the end
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: meter_step

### input_take

`static inline float input_take(int *over)`  (line 34)

- **needs**: the try-out page only
- **gives**: half of what the output meter is given, never over
- **touches**: *over
- **fails**: never
- calls: nothing of ours
- called by: meter_step

### peak_take

`static inline int peak_take(int s)`  (line 34)

- **needs**: the try-out page only
- **gives**: 88 for DST, else 0
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: over_create, over_run

### cpu_now

`static inline float cpu_now(void)`  (line 35)

- **needs**: the PC's version
- **gives**: the load the simulator was given
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: cpu_step

### cpu_top

`static inline float cpu_top(int anew)`  (line 36)

- **needs**: the PC's version
- **gives**: the highest load since the last anew
- **touches**: its memory
- **fails**: never
- calls: nothing of ours
- called by: cpu_max_step

### over_take#2

`static inline int over_take(void)`  (line 38)

- **needs**: main loop
- **gives**: 1 when a side went over the converters' end since the last call
- **touches**: e_over is 0 again
- **fails**: an overload between reading and clearing is lost, the next block tells again
- calls: nothing of ours
- called by: meter_step

### level_take#2

`static inline float level_take(void)`  (line 38)

- **needs**: main loop
- **gives**: the highest level since the last call, 1 the converters' end
- **touches**: e_peak is 0 again
- **fails**: as over_take()
- calls: nothing of ours
- called by: meter_step

### cpu_now#2

`static inline float cpu_now(void)`  (line 41)

- **needs**: nothing
- **gives**: what the last block of sound took, in percent
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: cpu_step

### cpu_top#2

`static inline float cpu_top(int anew)`  (line 42)

- **needs**: nothing
- **gives**: the most a block took since the last call with anew, in percent
- **touches**: the figure at 0x2025f368 when anew
- **fails**: never
- calls: nothing of ours
- called by: cpu_max_step

## ui/gfx.h

### mix

`static uint32_t mix(uint32_t a, uint32_t b, int t)`  (line 7)

- **needs**: two colors, t 0 (a) to 256 (b)
- **gives**: the color between
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: proc, ring, round_box, text

### box

`static void box(int x, int y, int w, int h, uint32_t c)`  (line 10)

- **needs**: fb set
- **gives**: the box is filled, cut at the screen's edges
- **touches**: the frame buffer fb
- **fails**: nothing for a box outside or without size
- calls: nothing of ours
- called by: arrow, aside, draw_bank, draw_cal, draw_check, draw_drums, draw_edit, draw_geq, draw_home, draw_list, draw_loop, draw_move, draw_over, draw_reset and 16 more

### root

`static float root(float x)`  (line 14)

- **needs**: x 0 or more
- **gives**: its square root
- **touches**: nothing
- **fails**: no number for less than 0
- calls: nothing of ours
- called by: ring, round_box, shape

### round_box

`static void round_box(int x, int y, int w, int h, int r, uint32_t c, uint32_t bg)`  (line 21)

- **needs**: r at most half of w and h; the whole box on the screen
- **gives**: filled, corners smooth against bg
- **touches**: the frame buffer
- **fails**: NOT cut at the edges in its corners: callers keep it on the screen
- calls: box, mix, root
- called by: card, chip, draw_bank, draw_cal, draw_drums, draw_feet, draw_geq, draw_home, draw_list, draw_loop, draw_midi, draw_over, draw_reset, draw_save and 3 more

### sin_turn

`static float sin_turn(float t)`  (line 32)

- **needs**: t an angle in turns, within what an int holds
- **gives**: its sine, to about 0.001
- **touches**: nothing
- **fails**: never
- calls: nothing of ours
- called by: ring, warp

### ring

`static void ring(int x, int y, int d, float th, float a, float b, uint32_t c, uint32_t rail, uint32_t bg)`  (line 34)

- **needs**: d x d points on the screen; a, b 0 to 1; th below d / 2
- **gives**: a knob's ring, the part from a to b in c, the rest in rail, everything else in the square bg
- **touches**: the frame buffer
- **fails**: never; NOT cut at the edges
- calls: mix, root, sin_turn
- called by: draw_home, item_draw, proc

### glyph

`static const glyph_t *glyph(const font_t *f, unsigned c)`  (line 48)

- **needs**: letters of f in order
- **gives**: the letter c
- **touches**: nothing
- **fails**: 0 when the font has none
- calls: nothing of ours
- called by: text, width

### utf

`static unsigned utf(const char **s)`  (line 49)

- **needs**: s at a letter, the text ends with a zero
- **gives**: the letter, s behind it; the inch mark of the original cabinet names is put right
- **touches**: the pointer at s
- **fails**: a broken byte counts as a letter of its own
- calls: nothing of ours
- called by: text, width

### width

`static int width(const font_t *f, const char *s)`  (line 55)

- **needs**: s ends with a zero
- **gives**: how many points wide the text is, letters there are not count as a dash
- **touches**: nothing
- **fails**: never
- calls: glyph, utf
- called by: before, feet, fit, head_right, loop_show, scene_chip, tabs_draw, text, text_mid, text_right, toast_draw

### text

`static int text(const font_t *f, int x, int y, const char *s, uint32_t c, uint32_t bg, int max)`  (line 57)

- **needs**: y the feet of the capitals; max 0 or the room
- **gives**: the text in c on bg, cut with dots when it is wider than max; where it ends
- **touches**: the frame buffer, cut at the screen's edges
- **fails**: never
- calls: glyph, mix, utf, width
- called by: card, draw_bank, draw_boot, draw_cal, draw_check, draw_drums, draw_edit, draw_feet, draw_geq, draw_home, draw_list, draw_loop, draw_midi, draw_move and 15 more

### text_mid

`static void text_mid(const font_t *f, int x, int w, int y, const char *s, uint32_t c, uint32_t bg)`  (line 72)

- **needs**: w the room from x on
- **gives**: the text in the middle of it, cut when too wide
- **touches**: the frame buffer
- **fails**: never
- calls: text, width
- called by: chip, draw_edit, draw_loop, draw_save, draw_tuner, item_draw, meter_draw

### text_right

`static void text_right(const font_t *f, int x, int y, const char *s, uint32_t c, uint32_t bg)`  (line 73)

- **needs**: nothing
- **gives**: the text ends at x
- **touches**: the frame buffer
- **fails**: never
- calls: text, width
- called by: before, draw_check, draw_drums, draw_edit, draw_list, draw_loop, draw_move, draw_over, draw_save, draw_setup, draw_start, draw_tuner, head_right, meter_draw
