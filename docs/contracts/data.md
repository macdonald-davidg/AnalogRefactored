# Contracts: data

Every table and every variable of our program (engine and screens) as the compiler placed them; written by `firmware/contracts/contracts.py compiled`. The addresses are those of a build of the sources as they stand and move with every build. The rule for all of them: a table is never written; a variable is written only by the functions whose contract names it under *touches*; what the audio interrupt shares with the main loop is a single word, or is changed with interrupts off. *Written by* and *read by* are found by name in the text of the functions (`firmware/contracts/cfuncs.py`): a local variable of the same name can put a function there that never touches the piece, none is left out.

## Program (from the flash, tables; never written)

374 pieces, 173,678 bytes

| Name | Address | Bytes | Where | Declared as | What | Written by | Read by |
|---|---|---|---|---|---|---|---|
| HEAD | 800e0000 | 16 | ui/start.c:7 | `__attribute__((section(".head"), used)) const struct` |  |  |  |
| KNOB_X | 8010c318 | 6 | ui/ui.c:163 | `static const int16_t KNOB_X[3]` | the three knobs stand under the display at its left end, its middle and its right end: a mark at the lower edge points from each card to its knob |  | to_knob |
| PAL | 8010c320 | 280 | ui/ui.c:10 | `static const uint32_t PAL[7][10]` | colour schemes: the pedal's own (gold on black), and two after the bodies of its sisters: GP-200R red, silver and black, GP-200X blue with red knobs; then four of our own: Forest, Neon, Copper, Ice. Every writing on every ground at least 4.5 to 1. The names stand in more.c, the same colours in ../editor/style.css. Colours that mean something (lamps, warnings, in tune) are the same in all |  |  |
| FLIST | 8010c438 | 33 | ui/more.c:15 | `static const uint8_t FLIST[]` | the functions in the order of the list; hold takes the first 16 and None, pairs all but Tap (as the firmware's own screen) | foot_step |  |
| t.26 | 8010c45c | 12 | engine/actions.c:89 or engine/bootarea.c:19 or engine/state.c:166 | static in act_register() or crc32() or old_layout() | see its contract | |  |
| at.25 | 8010c468 | 36 | engine/actions.c:50 or engine/actions.c:57 or engine/frame.c:47 | static in act_event() or act_run() or equalise() | see its contract | |  |
| GK | 8010c48c | 24 | ui/more.c:141 | `static const uint8_t GK[8][3]` | band: frequency, gain, Q; high cut is 8 |  | geq_item |
| ENUMS | 8010c4a4 | 1,168 | ui/gen/tables.h:194 | `static const enum_t ENUMS[]` |  |  | in_words, value |
| SET | 8010c934 | 96 | ui/ui.c:498 | `static const char SET[]` |  |  | draw_save, save_event, where |
| s.39 | 8010c994 | 6 | engine/wire.c:35 or ui/more.c:69 or ui/ui.c:100 | static in editor_poll() or setup_turn() or cpu() | see its contract | |  |
| go_to.40 | 8010c99c | 17 | ui/more.c:84 | static in setup_event() | see its contract | |  |
| SLOTS | 8010c9b0 | 44 | ui/ui.c:35 | `static const char *const SLOTS[]` |  |  | block_name, draw_edit, draw_home, draw_list, draw_move, draw_over, draw_start, empty_switch and 5 more |
| o.80 | 8010c9dc | 6 | ui/ui.c:43 | static in plain() | see its contract | |  |
| F16 | 8010c9e4 | 8 | ui/gen/font.h:2727 | `static const font_t F16` |  | before, draw_check, draw_drums, draw_edit, draw_feet, draw_geq, draw_home, draw_list and 18 more |  |
| F19 | 8010c9ec | 8 | ui/gen/font.h:2729 | `static const font_t F19` |  | card, draw_bank, draw_boot, draw_cal, draw_drums, draw_edit, draw_feet, draw_geq and 14 more |  |
| F34 | 8010c9f4 | 8 | ui/gen/font.h:2735 | `static const font_t F34` |  | draw_boot, draw_cal, draw_edit, draw_geq, draw_home, draw_loop, draw_over, draw_reset and 4 more |  |
| a.20 | 8010c9fc | 16 | engine/midi.c:58 or ui/more.c:175 or ui/more.c:312 | static in midi_drums() or draw_cal() or midi_leave() | see its contract | |  |
| F28 | 8010ca0c | 8 | ui/gen/font.h:2733 | `static const font_t F28` |  | card, draw_bank, draw_boot, draw_cal, draw_check, draw_edit, draw_geq, draw_home and 10 more |  |
| b.19 | 8010ca14 | 16 | engine/editor.c:130 or engine/store.c:19 or engine/wire.c:35 | static in record() or flash_is() or editor_poll() | see its contract | |  |
| F23 | 8010ca24 | 8 | ui/gen/font.h:2731 | `static const font_t F23` |  | card, draw_bank, draw_boot, draw_drums, draw_edit, draw_geq, draw_home, draw_list and 8 more |  |
| f.70 | 8010ca2c | 12 | ui/more.c:152 or ui/more.c:257 or ui/ui.c:159 | static in draw_geq() or draw_loop() or toast_draw() | see its contract | |  |
| l.69 | 8010ca38 | 16 | ui/ui.c:159 | static in toast_draw() | see its contract | |  |
| LISTS | 8010ca48 | 756 | ui/gen/tables.h:193 | `static const char *const *const LISTS[]` |  |  | value |
| f.51 | 8010cd3c | 12 | ui/more.c:152 or ui/more.c:257 or ui/ui.c:159 | static in draw_geq() or draw_loop() or toast_draw() | see its contract | |  |
| F44 | 8010cd48 | 8 | ui/gen/font.h:2737 | `static const font_t F44` |  | draw_bank, draw_home, draw_list, item_draw |  |
| vf.54 | 8010cd50 | 20 | ui/ui.c:397 | static in item_draw() | see its contract | |  |
| wf.53 | 8010cd64 | 16 | inside a function | a constant of its own | | |  |
| fr.24 | 8010cd74 | 16 | ui/more.c:146 | static in draw_geq() | see its contract | |  |
| fn.23 | 8010cd84 | 32 | ui/more.c:146 | static in draw_geq() | see its contract | |  |
| f.22 | 8010cda4 | 12 | ui/more.c:152 or ui/more.c:257 or ui/ui.c:159 | static in draw_geq() or draw_loop() or toast_draw() | see its contract | |  |
| tb.21 | 8010cdb0 | 36 | ui/more.c:144 | static in draw_geq() | see its contract | |  |
| lamps.48 | 8010cdd4 | 8 | ui/ui.c:557 | static in bank_create() | see its contract | |  |
| z.66 | 8010cddc | 4 | engine/midi.c:58 or ui/ui.c:227 | static in midi_drums() or meter_draw() | see its contract | |  |
| LAMP_BLOCK | 8010cde0 | 11 | ui/fw.h:13 | `__attribute__((unused)) static const uint8_t LAMP_BLOCK[11]` | colours of the lamps, for footswitches (engine/actions.c) and the same on the display (ui.c): 1 red, 2 green, 4 blue and their sums. By block; by footswitch function. A CTRL switch that is on shows the first block it switches |  | foot |
| F72 | 8010cdec | 8 | ui/gen/font.h:2739 | `static const font_t F72` |  | draw_start |  |
| say.6 | 8010cdf4 | 24 | ui/more.c:335 | static in draw_start() | see its contract | |  |
| MARK | 8010ce0c | 12 | engine/wire.c:6 | `static const uint8_t MARK[8]` |  |  | editor_push, frame |
| TINT | 8010ce18 | 36 | ui/ui.c:30 | `static const uint32_t TINT[9]` | the lamps' eight colours as the display shows them: lit, and dimmed for what is off |  | draw_edit, draw_home, draw_list, draw_move, draw_start, feet |
| SHADE | 8010ce3c | 36 | ui/ui.c:30 | `static const uint32_t TINT[9]` | the lamps' eight colours as the display shows them: lit, and dimmed for what is off |  | draw_edit, draw_home, draw_move, draw_start |
| F124 | 8010ce60 | 8 | ui/gen/font.h:2741 | `static const font_t F124` |  | draw_bank, draw_home, draw_tuner |  |
| f.46 | 8010ce68 | 12 | ui/more.c:152 or ui/more.c:257 or ui/ui.c:159 | static in draw_geq() or draw_loop() or toast_draw() | see its contract | |  |
| C.4 | 8010ce74 | 20 | ui/check.c:13 or ui/check.c:36 | static in draw_check() or check_run() | see its contract | |  |
| K.3 | 8010ce88 | 60 | ui/check.c:14 | static in draw_check() | see its contract | |  |
| A.2 | 8010cec4 | 36 | engine/drv.c:170 or engine/state.c:165 | static in codecs() or old_layout() | see its contract | |  |
| L.1 | 8010cee8 | 16 | ui/check.c:21 | static in draw_check() | see its contract | |  |
| C.5 | 8010cef8 | 4 | ui/check.c:13 or ui/check.c:36 | static in draw_check() or check_run() | see its contract | |  |
| h.16 | 8010cefc | 16 | ui/more.c:223 or ui/ui.c:513 | static in draw_drums() or draw_save() | see its contract | |  |
| n.67 | 8010cf0c | 136 | engine/drv.c:69 or engine/state.c:87 or ui/more.c:11 | static in v_pins() or tap() or foot_name() | see its contract | |  |
| pair.27 | 8010cf94 | 16 | ui/more.c:95 | static in draw_feet() | see its contract | |  |
| n.18 | 8010cfa4 | 12 | engine/drv.c:69 or engine/state.c:87 or ui/more.c:11 | static in v_pins() or tap() or foot_name() | see its contract | |  |
| d.17 | 8010cfb0 | 12 | inside a function | a constant of its own | | |  |
| h.49 | 8010cfbc | 12 | ui/more.c:223 or ui/ui.c:513 | static in draw_drums() or draw_save() | see its contract | |  |
| LAMP_FOOT | 8010cfc8 | 34 | ui/fw.h:13 | `__attribute__((unused)) static const uint8_t LAMP_BLOCK[11]` | colours of the lamps, for footswitches (engine/actions.c) and the same on the display (ui.c): 1 red, 2 green, 4 blue and their sums. By block; by footswitch function. A CTRL switch that is on shows the first block it switches |  | foot |
| st.15 | 8010cfec | 24 | ui/more.c:249 | static in draw_loop() | see its contract | |  |
| f.14 | 8010d004 | 12 | ui/more.c:152 or ui/more.c:257 or ui/ui.c:159 | static in draw_geq() or draw_loop() or toast_draw() | see its contract | |  |
| big.13 | 8010d010 | 24 | ui/more.c:258 or ui/ui.c:272 | static in draw_loop() or draw_home() | see its contract | |  |
| top.12 | 8010d028 | 32 | ui/more.c:258 | static in draw_loop() | see its contract | |  |
| low.11 | 8010d048 | 32 | inside a function | a constant of its own | | |  |
| TUNING | 8010d068 | 144 | ui/ui.c:566 | `static const struct` | strings from the lowest, as MIDI numbers |  | draw_tuner |
| semi.45 | 8010d0f8 | 7 | ui/ui.c:581 | static in draw_tuner() | see its contract | |  |
| n.42 | 8010d100 | 48 | engine/drv.c:69 or engine/state.c:87 or ui/more.c:11 | static in v_pins() or tap() or foot_name() | see its contract | |  |
| names.43 | 8010d130 | 12 | inside a function | a constant of its own | | |  |
| modes.44 | 8010d13c | 12 | ui/ui.c:581 | static in draw_tuner() | see its contract | |  |
| c.41 | 8010d148 | 3 | engine/drums.c:31 or ui/ui.c:594 | static in unpack() or t_leds() | see its contract | |  |
| STITLE | 8010d14c | 68 | ui/more.c:31 | `static const char *const STITLE[]` |  |  | draw_setup |
| in.38 | 8010d190 | 16 | ui/more.c:35 | static in setup_item() | see its contract | |  |
| load.37 | 8010d1a0 | 16 | ui/more.c:38 | static in setup_item() | see its contract | |  |
| SETS | 8010d1b0 | 12 | ui/more.c:93 | `static const char *const SETS[]` |  |  | draw_feet |
| md.36 | 8010d1b0 | 12 | inside a function | a constant of its own | | |  |
| cv.35 | 8010d1bc | 12 | inside a function | a constant of its own | | |  |
| jk.34 | 8010d1c8 | 12 | inside a function | a constant of its own | | |  |
| so.33 | 8010d1d4 | 12 | inside a function | a constant of its own | | |  |
| ss.32 | 8010d1e0 | 16 | ui/more.c:47 | static in setup_item() | see its contract | |  |
| cl.31 | 8010d1f0 | 20 | inside a function | a constant of its own | | |  |
| vw.30 | 8010d204 | 8 | inside a function | a constant of its own | | |  |
| n.29 | 8010d20c | 28 | engine/drv.c:69 or engine/state.c:87 or ui/more.c:11 | static in v_pins() or tap() or foot_name() | see its contract | |  |
| c.28 | 8010d228 | 28 | engine/drums.c:31 or ui/ui.c:594 | static in unpack() or t_leds() | see its contract | |  |
| STABS | 8010d244 | 68 | ui/more.c:30 | `static const char *const STABS[]` |  |  | draw_setup |
| pn.55 | 8010d288 | 12 | ui/ui.c:339 | static in item() | see its contract | |  |
| CABS | 8010d294 | 12 | ui/ui.c:362 | `static const char *const GROUPS[]` | the list of effects |  | draw_list |
| GROUPS | 8010d2a0 | 20 | ui/ui.c:362 | `static const char *const GROUPS[]` | the list of effects |  | draw_list |
| nf.56 | 8010d2b4 | 12 | ui/ui.c:378 | static in draw_list() | see its contract | |  |
| tf.57 | 8010d2c0 | 12 | ui/ui.c:411 | static in draw_edit() | see its contract | |  |
| PTABS | 8010d2cc | 40 | ui/ui.c:317 | `static const char *const PTABS[]` |  |  | draw_edit |
| stage.75 | 8010d2f4 | 16 | inside a function | a constant of its own | | |  |
| big.72 | 8010d304 | 16 | ui/more.c:258 or ui/ui.c:272 | static in draw_loop() or draw_home() | see its contract | |  |
| f.71 | 8010d314 | 12 | ui/more.c:152 or ui/more.c:257 or ui/ui.c:159 | static in draw_geq() or draw_loop() or toast_draw() | see its contract | |  |
| cc.9 | 8010d320 | 4 | inside a function | a constant of its own | | |  |
| acts.8 | 8010d324 | 4 | ui/ui.c:129 | static in bind_all() | see its contract | |  |
| combo.7 | 8010d328 | 4 | inside a function | a constant of its own | | |  |
| ABOUT | 8010d32c | 5,712 | ui/gen/tables.h:488 | `static const about_t ABOUT[]` |  |  | about |
| L188 | 8010e97c | 16 | ui/gen/tables.h:192 | `static const char *const L188[]` |  |  |  |
| L187 | 8010e98c | 8 | ui/gen/tables.h:191 | `static const char *const L187[]` |  |  |  |
| L186 | 8010e994 | 8 | ui/gen/tables.h:190 | `static const char *const L186[]` |  |  |  |
| L185 | 8010e99c | 12 | ui/gen/tables.h:189 | `static const char *const L185[]` |  |  |  |
| L184 | 8010e9a8 | 20 | ui/gen/tables.h:188 | `static const char *const L184[]` |  |  |  |
| L183 | 8010e9bc | 12 | ui/gen/tables.h:187 | `static const char *const L183[]` |  |  |  |
| L182 | 8010e9c8 | 12 | ui/gen/tables.h:186 | `static const char *const L182[]` |  |  |  |
| L181 | 8010e9d4 | 8 | ui/gen/tables.h:185 | `static const char *const L181[]` |  |  |  |
| L180 | 8010e9dc | 48 | ui/gen/tables.h:184 | `static const char *const L180[]` |  |  |  |
| L179 | 8010ea0c | 8 | ui/gen/tables.h:183 | `static const char *const L179[]` |  |  |  |
| L178 | 8010ea14 | 16 | ui/gen/tables.h:182 | `static const char *const L178[]` |  |  |  |
| L177 | 8010ea24 | 8 | ui/gen/tables.h:181 | `static const char *const L177[]` |  |  |  |
| L176 | 8010ea2c | 12 | ui/gen/tables.h:180 | `static const char *const L176[]` |  |  |  |
| L175 | 8010ea38 | 12 | ui/gen/tables.h:179 | `static const char *const L175[]` |  |  |  |
| L174 | 8010ea44 | 48 | ui/gen/tables.h:178 | `static const char *const L174[]` |  |  |  |
| L173 | 8010ea74 | 16 | ui/gen/tables.h:177 | `static const char *const L173[]` |  |  |  |
| L172 | 8010ea84 | 12 | ui/gen/tables.h:176 | `static const char *const L172[]` |  |  |  |
| L171 | 8010ea90 | 16 | ui/gen/tables.h:175 | `static const char *const L171[]` |  |  |  |
| L170 | 8010eaa0 | 12 | ui/gen/tables.h:174 | `static const char *const L170[]` |  |  |  |
| L169 | 8010eaac | 28 | ui/gen/tables.h:173 | `static const char *const L169[]` |  |  |  |
| L168 | 8010eac8 | 24 | ui/gen/tables.h:172 | `static const char *const L168[]` |  |  |  |
| L167 | 8010eae0 | 8 | ui/gen/tables.h:171 | `static const char *const L167[]` |  |  |  |
| L166 | 8010eae8 | 8 | ui/gen/tables.h:170 | `static const char *const L166[]` |  |  |  |
| L165 | 8010eaf0 | 12 | ui/gen/tables.h:169 | `static const char *const L165[]` |  |  |  |
| L164 | 8010eafc | 12 | ui/gen/tables.h:168 | `static const char *const L164[]` |  |  |  |
| L163 | 8010eb08 | 12 | ui/gen/tables.h:167 | `static const char *const L163[]` |  |  |  |
| L162 | 8010eb14 | 16 | ui/gen/tables.h:166 | `static const char *const L162[]` |  |  |  |
| L161 | 8010eb24 | 32 | ui/gen/tables.h:165 | `static const char *const L161[]` |  |  |  |
| L160 | 8010eb44 | 12 | ui/gen/tables.h:164 | `static const char *const L160[]` |  |  |  |
| L159 | 8010eb50 | 32 | ui/gen/tables.h:163 | `static const char *const L159[]` |  |  |  |
| L158 | 8010eb70 | 16 | ui/gen/tables.h:162 | `static const char *const L158[]` |  |  |  |
| L157 | 8010eb80 | 20 | ui/gen/tables.h:161 | `static const char *const L157[]` |  |  |  |
| L156 | 8010eb94 | 24 | ui/gen/tables.h:160 | `static const char *const L156[]` |  |  |  |
| L155 | 8010ebac | 20 | ui/gen/tables.h:159 | `static const char *const L155[]` |  |  |  |
| L154 | 8010ebc0 | 12 | ui/gen/tables.h:158 | `static const char *const L154[]` |  |  |  |
| L153 | 8010ebcc | 16 | ui/gen/tables.h:157 | `static const char *const L153[]` |  |  |  |
| L152 | 8010ebdc | 24 | ui/gen/tables.h:156 | `static const char *const L152[]` |  |  |  |
| L151 | 8010ebf4 | 8 | ui/gen/tables.h:155 | `static const char *const L151[]` |  |  |  |
| L150 | 8010ebfc | 16 | ui/gen/tables.h:154 | `static const char *const L150[]` |  |  |  |
| L149 | 8010ec0c | 8 | ui/gen/tables.h:153 | `static const char *const L149[]` |  |  |  |
| L148 | 8010ec14 | 12 | ui/gen/tables.h:152 | `static const char *const L148[]` |  |  |  |
| L147 | 8010ec20 | 8 | ui/gen/tables.h:151 | `static const char *const L147[]` |  |  |  |
| L146 | 8010ec28 | 12 | ui/gen/tables.h:150 | `static const char *const L146[]` |  |  |  |
| L145 | 8010ec34 | 8 | ui/gen/tables.h:149 | `static const char *const L145[]` |  |  |  |
| L144 | 8010ec3c | 12 | ui/gen/tables.h:148 | `static const char *const L144[]` |  |  |  |
| L143 | 8010ec48 | 12 | ui/gen/tables.h:147 | `static const char *const L143[]` |  |  |  |
| L142 | 8010ec54 | 8 | ui/gen/tables.h:146 | `static const char *const L142[]` |  |  |  |
| L141 | 8010ec5c | 12 | ui/gen/tables.h:145 | `static const char *const L141[]` |  |  |  |
| L140 | 8010ec68 | 12 | ui/gen/tables.h:144 | `static const char *const L140[]` |  |  |  |
| L139 | 8010ec74 | 12 | ui/gen/tables.h:143 | `static const char *const L139[]` |  |  |  |
| L138 | 8010ec80 | 28 | ui/gen/tables.h:142 | `static const char *const L138[]` |  |  |  |
| L137 | 8010ec9c | 16 | ui/gen/tables.h:141 | `static const char *const L137[]` |  |  |  |
| L136 | 8010ecac | 8 | ui/gen/tables.h:140 | `static const char *const L136[]` |  |  |  |
| L135 | 8010ecb4 | 8 | ui/gen/tables.h:139 | `static const char *const L135[]` |  |  |  |
| L134 | 8010ecbc | 12 | ui/gen/tables.h:138 | `static const char *const L134[]` |  |  |  |
| L133 | 8010ecc8 | 8 | ui/gen/tables.h:137 | `static const char *const L133[]` |  |  |  |
| L132 | 8010ecd0 | 32 | ui/gen/tables.h:136 | `static const char *const L132[]` |  |  |  |
| L131 | 8010ecf0 | 28 | ui/gen/tables.h:135 | `static const char *const L131[]` |  |  |  |
| L130 | 8010ed0c | 24 | ui/gen/tables.h:134 | `static const char *const L130[]` |  |  |  |
| L129 | 8010ed24 | 24 | ui/gen/tables.h:133 | `static const char *const L129[]` |  |  |  |
| L128 | 8010ed3c | 24 | ui/gen/tables.h:132 | `static const char *const L128[]` |  |  |  |
| L127 | 8010ed54 | 12 | ui/gen/tables.h:131 | `static const char *const L127[]` |  |  |  |
| L126 | 8010ed60 | 20 | ui/gen/tables.h:130 | `static const char *const L126[]` |  |  |  |
| L125 | 8010ed74 | 40 | ui/gen/tables.h:129 | `static const char *const L125[]` |  |  |  |
| L124 | 8010ed9c | 8 | ui/gen/tables.h:128 | `static const char *const L124[]` |  |  |  |
| L123 | 8010eda4 | 24 | ui/gen/tables.h:127 | `static const char *const L123[]` |  |  |  |
| L122 | 8010edbc | 8 | ui/gen/tables.h:126 | `static const char *const L122[]` |  |  |  |
| L121 | 8010edc4 | 16 | ui/gen/tables.h:125 | `static const char *const L121[]` |  |  |  |
| L120 | 8010edd4 | 12 | ui/gen/tables.h:124 | `static const char *const L120[]` |  |  |  |
| L119 | 8010ede0 | 12 | ui/gen/tables.h:123 | `static const char *const L119[]` |  |  |  |
| L118 | 8010edec | 20 | ui/gen/tables.h:122 | `static const char *const L118[]` |  |  |  |
| L117 | 8010ee00 | 16 | ui/gen/tables.h:121 | `static const char *const L117[]` |  |  |  |
| L116 | 8010ee10 | 24 | ui/gen/tables.h:120 | `static const char *const L116[]` |  |  |  |
| L115 | 8010ee28 | 8 | ui/gen/tables.h:119 | `static const char *const L115[]` |  |  |  |
| L114 | 8010ee30 | 16 | ui/gen/tables.h:118 | `static const char *const L114[]` |  |  |  |
| L113 | 8010ee40 | 8 | ui/gen/tables.h:117 | `static const char *const L113[]` |  |  |  |
| L112 | 8010ee48 | 8 | ui/gen/tables.h:116 | `static const char *const L112[]` |  |  |  |
| L111 | 8010ee50 | 8 | ui/gen/tables.h:115 | `static const char *const L111[]` |  |  |  |
| L110 | 8010ee58 | 8 | ui/gen/tables.h:114 | `static const char *const L110[]` |  |  |  |
| L109 | 8010ee60 | 8 | ui/gen/tables.h:113 | `static const char *const L109[]` |  |  |  |
| L108 | 8010ee68 | 8 | ui/gen/tables.h:112 | `static const char *const L108[]` |  |  |  |
| L107 | 8010ee70 | 16 | ui/gen/tables.h:111 | `static const char *const L107[]` |  |  |  |
| L106 | 8010ee80 | 8 | ui/gen/tables.h:110 | `static const char *const L106[]` |  |  |  |
| L105 | 8010ee88 | 8 | ui/gen/tables.h:109 | `static const char *const L105[]` |  |  |  |
| L104 | 8010ee90 | 12 | ui/gen/tables.h:108 | `static const char *const L104[]` |  |  |  |
| L103 | 8010ee9c | 8 | ui/gen/tables.h:107 | `static const char *const L103[]` |  |  |  |
| L102 | 8010eea4 | 12 | ui/gen/tables.h:106 | `static const char *const L102[]` |  |  |  |
| L101 | 8010eeb0 | 8 | ui/gen/tables.h:105 | `static const char *const L101[]` |  |  |  |
| L100 | 8010eeb8 | 12 | ui/gen/tables.h:104 | `static const char *const L100[]` |  |  |  |
| L99 | 8010eec4 | 20 | ui/gen/tables.h:103 | `static const char *const L99[]` |  |  |  |
| L98 | 8010eed8 | 28 | ui/gen/tables.h:102 | `static const char *const L98[]` |  |  |  |
| L97 | 8010eef4 | 28 | ui/gen/tables.h:101 | `static const char *const L97[]` |  |  |  |
| L96 | 8010ef10 | 12 | ui/gen/tables.h:100 | `static const char *const L96[]` |  |  |  |
| L95 | 8010ef1c | 12 | ui/gen/tables.h:99 | `static const char *const L95[]` |  |  |  |
| L94 | 8010ef28 | 12 | ui/gen/tables.h:98 | `static const char *const L94[]` |  |  |  |
| L93 | 8010ef34 | 8 | ui/gen/tables.h:97 | `static const char *const L93[]` |  |  |  |
| L92 | 8010ef3c | 8 | ui/gen/tables.h:96 | `static const char *const L92[]` |  |  |  |
| L91 | 8010ef44 | 12 | ui/gen/tables.h:95 | `static const char *const L91[]` |  |  |  |
| L90 | 8010ef50 | 12 | ui/gen/tables.h:94 | `static const char *const L90[]` |  |  |  |
| L89 | 8010ef5c | 8 | ui/gen/tables.h:93 | `static const char *const L89[]` |  |  |  |
| L88 | 8010ef64 | 12 | ui/gen/tables.h:92 | `static const char *const L88[]` |  |  |  |
| L87 | 8010ef70 | 12 | ui/gen/tables.h:91 | `static const char *const L87[]` |  |  |  |
| L86 | 8010ef7c | 8 | ui/gen/tables.h:90 | `static const char *const L86[]` |  |  |  |
| L85 | 8010ef84 | 8 | ui/gen/tables.h:89 | `static const char *const L85[]` |  |  |  |
| L84 | 8010ef8c | 8 | ui/gen/tables.h:88 | `static const char *const L84[]` |  |  |  |
| L83 | 8010ef94 | 8 | ui/gen/tables.h:87 | `static const char *const L83[]` |  |  |  |
| L82 | 8010ef9c | 8 | ui/gen/tables.h:86 | `static const char *const L82[]` |  |  |  |
| L81 | 8010efa4 | 8 | ui/gen/tables.h:85 | `static const char *const L81[]` |  |  |  |
| L80 | 8010efac | 12 | ui/gen/tables.h:84 | `static const char *const L80[]` |  |  |  |
| L79 | 8010efb8 | 8 | ui/gen/tables.h:83 | `static const char *const L79[]` |  |  |  |
| L78 | 8010efc0 | 12 | ui/gen/tables.h:82 | `static const char *const L78[]` |  |  |  |
| L77 | 8010efcc | 16 | ui/gen/tables.h:81 | `static const char *const L77[]` |  |  |  |
| L76 | 8010efdc | 12 | ui/gen/tables.h:80 | `static const char *const L76[]` |  |  |  |
| L75 | 8010efe8 | 12 | ui/gen/tables.h:79 | `static const char *const L75[]` |  |  |  |
| L74 | 8010eff4 | 8 | ui/gen/tables.h:78 | `static const char *const L74[]` |  |  |  |
| L73 | 8010effc | 8 | ui/gen/tables.h:77 | `static const char *const L73[]` |  |  |  |
| L72 | 8010f004 | 8 | ui/gen/tables.h:76 | `static const char *const L72[]` |  |  |  |
| L71 | 8010f00c | 8 | ui/gen/tables.h:75 | `static const char *const L71[]` |  |  |  |
| L70 | 8010f014 | 8 | ui/gen/tables.h:74 | `static const char *const L70[]` |  |  |  |
| L69 | 8010f01c | 12 | ui/gen/tables.h:73 | `static const char *const L69[]` |  |  |  |
| L68 | 8010f028 | 12 | ui/gen/tables.h:72 | `static const char *const L68[]` |  |  |  |
| L67 | 8010f034 | 8 | ui/gen/tables.h:71 | `static const char *const L67[]` |  |  |  |
| L66 | 8010f03c | 12 | ui/gen/tables.h:70 | `static const char *const L66[]` |  |  |  |
| L65 | 8010f048 | 8 | ui/gen/tables.h:69 | `static const char *const L65[]` |  |  |  |
| L64 | 8010f050 | 12 | ui/gen/tables.h:68 | `static const char *const L64[]` |  |  |  |
| L63 | 8010f05c | 12 | ui/gen/tables.h:67 | `static const char *const L63[]` |  |  |  |
| L62 | 8010f068 | 16 | ui/gen/tables.h:66 | `static const char *const L62[]` |  |  |  |
| L61 | 8010f078 | 12 | ui/gen/tables.h:65 | `static const char *const L61[]` |  |  |  |
| L60 | 8010f084 | 8 | ui/gen/tables.h:64 | `static const char *const L60[]` |  |  |  |
| L59 | 8010f08c | 24 | ui/gen/tables.h:63 | `static const char *const L59[]` |  |  |  |
| L58 | 8010f0a4 | 8 | ui/gen/tables.h:62 | `static const char *const L58[]` |  |  |  |
| L57 | 8010f0ac | 12 | ui/gen/tables.h:61 | `static const char *const L57[]` |  |  |  |
| L56 | 8010f0b8 | 8 | ui/gen/tables.h:60 | `static const char *const L56[]` |  |  |  |
| L55 | 8010f0c0 | 12 | ui/gen/tables.h:59 | `static const char *const L55[]` |  |  |  |
| L54 | 8010f0cc | 12 | ui/gen/tables.h:58 | `static const char *const L54[]` |  |  |  |
| L53 | 8010f0d8 | 8 | ui/gen/tables.h:57 | `static const char *const L53[]` |  |  |  |
| L52 | 8010f0e0 | 8 | ui/gen/tables.h:56 | `static const char *const L52[]` |  |  |  |
| L51 | 8010f0e8 | 8 | ui/gen/tables.h:55 | `static const char *const L51[]` |  |  |  |
| L50 | 8010f0f0 | 8 | ui/gen/tables.h:54 | `static const char *const L50[]` |  |  |  |
| L49 | 8010f0f8 | 12 | ui/gen/tables.h:53 | `static const char *const L49[]` |  |  |  |
| L48 | 8010f104 | 8 | ui/gen/tables.h:52 | `static const char *const L48[]` |  |  |  |
| L47 | 8010f10c | 16 | ui/gen/tables.h:51 | `static const char *const L47[]` |  |  |  |
| L46 | 8010f11c | 12 | ui/gen/tables.h:50 | `static const char *const L46[]` |  |  |  |
| L45 | 8010f128 | 12 | ui/gen/tables.h:49 | `static const char *const L45[]` |  |  |  |
| L44 | 8010f134 | 20 | ui/gen/tables.h:48 | `static const char *const L44[]` |  |  |  |
| L43 | 8010f148 | 28 | ui/gen/tables.h:47 | `static const char *const L43[]` |  |  |  |
| L42 | 8010f164 | 24 | ui/gen/tables.h:46 | `static const char *const L42[]` |  |  |  |
| L41 | 8010f17c | 64 | ui/gen/tables.h:45 | `static const char *const L41[]` |  |  |  |
| L40 | 8010f1bc | 20 | ui/gen/tables.h:44 | `static const char *const L40[]` |  |  |  |
| L39 | 8010f1d0 | 28 | ui/gen/tables.h:43 | `static const char *const L39[]` |  |  |  |
| L38 | 8010f1ec | 16 | ui/gen/tables.h:42 | `static const char *const L38[]` |  |  |  |
| L37 | 8010f1fc | 24 | ui/gen/tables.h:41 | `static const char *const L37[]` |  |  |  |
| L36 | 8010f214 | 20 | ui/gen/tables.h:40 | `static const char *const L36[]` |  |  |  |
| L35 | 8010f228 | 8 | ui/gen/tables.h:39 | `static const char *const L35[]` |  |  |  |
| L34 | 8010f230 | 8 | ui/gen/tables.h:38 | `static const char *const L34[]` |  |  |  |
| L33 | 8010f238 | 24 | ui/gen/tables.h:37 | `static const char *const L33[]` |  |  |  |
| L32 | 8010f250 | 8 | ui/gen/tables.h:36 | `static const char *const L32[]` |  |  |  |
| L31 | 8010f258 | 12 | ui/gen/tables.h:35 | `static const char *const L31[]` |  |  |  |
| L30 | 8010f264 | 12 | ui/gen/tables.h:34 | `static const char *const L30[]` |  |  |  |
| L29 | 8010f270 | 32 | ui/gen/tables.h:33 | `static const char *const L29[]` |  |  |  |
| L28 | 8010f290 | 16 | ui/gen/tables.h:32 | `static const char *const L28[]` |  |  |  |
| L27 | 8010f2a0 | 16 | ui/gen/tables.h:31 | `static const char *const L27[]` |  |  |  |
| L26 | 8010f2b0 | 16 | ui/gen/tables.h:30 | `static const char *const L26[]` |  |  |  |
| L25 | 8010f2c0 | 12 | ui/gen/tables.h:29 | `static const char *const L25[]` |  |  |  |
| L24 | 8010f2cc | 12 | ui/gen/tables.h:28 | `static const char *const L24[]` |  |  |  |
| L23 | 8010f2d8 | 12 | ui/gen/tables.h:27 | `static const char *const L23[]` |  |  |  |
| L22 | 8010f2e4 | 8 | ui/gen/tables.h:26 | `static const char *const L22[]` |  |  |  |
| L21 | 8010f2ec | 12 | ui/gen/tables.h:25 | `static const char *const L21[]` |  |  |  |
| L20 | 8010f2f8 | 12 | ui/gen/tables.h:24 | `static const char *const L20[]` |  |  |  |
| L19 | 8010f304 | 12 | ui/gen/tables.h:23 | `static const char *const L19[]` |  |  |  |
| L18 | 8010f310 | 8 | ui/gen/tables.h:22 | `static const char *const L18[]` |  |  |  |
| L17 | 8010f318 | 8 | ui/gen/tables.h:21 | `static const char *const L17[]` |  |  |  |
| L16 | 8010f320 | 40 | ui/gen/tables.h:20 | `static const char *const L16[]` |  |  |  |
| L15 | 8010f348 | 16 | ui/gen/tables.h:19 | `static const char *const L15[]` |  |  |  |
| L14 | 8010f358 | 28 | ui/gen/tables.h:18 | `static const char *const L14[]` |  |  |  |
| L13 | 8010f374 | 20 | ui/gen/tables.h:17 | `static const char *const L13[]` |  |  |  |
| L12 | 8010f388 | 32 | ui/gen/tables.h:16 | `static const char *const L12[]` |  |  |  |
| L11 | 8010f3a8 | 8 | ui/gen/tables.h:15 | `static const char *const L11[]` |  |  |  |
| L10 | 8010f3b0 | 20 | ui/gen/tables.h:14 | `static const char *const L10[]` |  |  |  |
| L9 | 8010f3c4 | 24 | ui/gen/tables.h:13 | `static const char *const L9[]` |  |  |  |
| L8 | 8010f3dc | 12 | ui/gen/tables.h:12 | `static const char *const L8[]` |  |  |  |
| L7 | 8010f3e8 | 16 | ui/gen/tables.h:11 | `static const char *const L7[]` |  |  |  |
| L6 | 8010f3f8 | 8 | ui/gen/tables.h:10 | `static const char *const L6[]` |  |  |  |
| L5 | 8010f400 | 12 | ui/gen/tables.h:9 | `static const char *const L5[]` |  |  |  |
| L4 | 8010f40c | 12 | ui/gen/tables.h:8 | `static const char *const L4[]` |  |  |  |
| L3 | 8010f418 | 12 | ui/gen/tables.h:7 | `static const char *const L3[]` |  |  |  |
| L2 | 8010f424 | 8 | ui/gen/tables.h:6 | `static const char *const L2[]` |  |  |  |
| L1 | 8010f42c | 12 | ui/gen/tables.h:5 | `static const char *const L1[]` |  |  |  |
| L0 | 8010f438 | 16 | ui/gen/tables.h:4 | `static const char *const L0[]` |  |  |  |
| G_F124 | 8010f448 | 304 | ui/gen/font.h:2740 | `static const glyph_t G_F124[]` |  |  |  |
| G_F72 | 8010f578 | 208 | ui/gen/font.h:2738 | `static const glyph_t G_F72[]` |  |  |  |
| G_F44 | 8010f648 | 1,632 | ui/gen/font.h:2736 | `static const glyph_t G_F44[]` |  |  |  |
| G_F34 | 8010fca8 | 1,632 | ui/gen/font.h:2734 | `static const glyph_t G_F34[]` |  |  |  |
| G_F28 | 80110308 | 1,632 | ui/gen/font.h:2732 | `static const glyph_t G_F28[]` |  |  |  |
| G_F23 | 80110968 | 1,632 | ui/gen/font.h:2730 | `static const glyph_t G_F23[]` |  |  |  |
| G_F19 | 80110fc8 | 1,632 | ui/gen/font.h:2728 | `static const glyph_t G_F19[]` |  |  |  |
| G_F16 | 80111628 | 1,632 | ui/gen/font.h:2726 | `static const glyph_t G_F16[]` |  |  |  |
| GBITS | 80111c88 | 130,470 | ui/gen/font.h:6 | `static const unsigned char GBITS[130470]` |  |  | text |
| SINC | 80131a30 | 512 | engine/gen/tuner_fir.h:5 | `static const float SINC[8][16]` |  |  | between |
| F.1 | 80131c30 | 48 | engine/frame.c:122 | static in pretend() | see its contract | |  |
| lv.10 | 80131c60 | 4 | engine/drums.c:14 | static in hit() | see its contract | |  |
| PAN | 80131c64 | 23 | engine/drums.c:10 | `static const int8_t PAN[]` | by voice letter, percent to the right |  | hit |
| STYLES | 80131c7c | 1,600 | engine/gen/patterns.h:6 | `static const style_t STYLES[]` |  | drums_block | drums_beat, drums_nudge |
| at.0 | 801322bc | 8 | engine/actions.c:50 or engine/actions.c:57 or engine/frame.c:47 | static in act_event() or act_run() or equalise() | see its contract | |  |
| FIR | 801322c4 | 192 | engine/gen/tuner_fir.h:4 | `static const float FIR[48]` | made by tuner_gen.py |  | e_tuner |
| nm.8 | 80132384 | 13 | engine/tuner.c:67 or ui/ui.c:74 | static in e_tuner() or capture_name() | see its contract | |  |
| sh.7 | 80132394 | 12 | engine/tuner.c:67 | static in e_tuner() | see its contract | |  |
| a.6 | 801323a0 | 1 | engine/midi.c:58 or ui/more.c:175 or ui/more.c:312 | static in midi_drums() or draw_cal() or midi_leave() | see its contract | |  |
| z.5 | 801323a1 | 1 | engine/midi.c:58 or ui/ui.c:227 | static in midi_drums() or meter_draw() | see its contract | |  |
| c.9 | 801323a4 | 8 | engine/drums.c:31 or ui/ui.c:594 | static in unpack() or t_leds() | see its contract | |  |
| HB | 801323ac | 32 | engine/looper.c:13 | `static const float HB[8]` | half-band low pass, 31 taps (Kaiser, 70 dB): the odd ones; the middle one is a half | v_lcd_init | e_loop |
| len.4 | 801323cc | 8 | engine/midi.c:72 or engine/wire.c:35 | static in e_midi() or editor_poll() | see its contract | |  |
| HITS | 801323d4 | 9,550 | engine/gen/patterns.h:5 | `static const uint8_t HITS[][2]` |  | drums_block, drums_nudge |  |
| B.55 | 80134924 | 36 | inside a function | a constant of its own | | |  |
| A.54 | 80134948 | 48 | engine/drv.c:170 or engine/state.c:165 | static in codecs() or old_layout() | see its contract | |  |
| RATE.3 | 80134978 | 14 | engine/usb.c:120 | static in usb_volume() | see its contract | |  |
| RANGE.2 | 80134988 | 8 | engine/usb.c:121 | static in usb_volume() | see its contract | |  |
| FEET | 80134990 | 60 | engine/state.c:204 | `static const int8_t FEET[3][20]` | ---- back to the start: 0 settings, 1 the factory's patches, 2 everything, 3 to 5 one mode of the footswitches ---- |  | defaults, reset_start |
| HZ.48 | 801349cc | 32 | engine/state.c:206 | static in defaults() | see its contract | |  |
| TYPE.47 | 801349ec | 80 | engine/state.c:208 | static in defaults() | see its contract | |  |
| none.31 | 80134a3c | 4 | engine/bootarea.c:46 or engine/bootarea.c:74 | static in program_ok() or boot_write() | see its contract | |  |
| BEATS | 80134a40 | 51 | engine/host.c:39 | `static const char BEATS[]` |  |  | knob_words |
| UNIT | 80134a74 | 136 | engine/host.c:35 | `static const struct` |  |  | in_words |
| EQK | 80134afc | 48 | engine/state.c:41 | `static const struct` | ---- global EQ: 31 values, switch, frequency, Q and gain by band ---- |  | geq_max, geq_min, geq_step |
| GENRE | 80134b2c | 32 | engine/gen/drum_names.h:4 | `static const char *const GENRE[]` | made by pattern_gen.py |  | drum_genre |
| FIRST | 80134b4c | 9 | engine/gen/drum_names.h:5 | `static const uint8_t FIRST[]` |  |  | drum_index_set, drum_pick, drum_style, drum_styles |
| STYLE | 80134b58 | 400 | engine/gen/drum_names.h:6 | `static const char *const STYLE[]` |  |  | drum_style |
| how.39 | 80134ce8 | 4 | engine/actions.c:89 | static in act_register() | see its contract | |  |
| SHELF | 80134cec | 32 | engine/store.c:62 | `static const shelf_t SHELF[2]` | captures; own cabinets, whose places are counted with the index sectors | enter_, shelf_open, shelf_put | entry, entry_at, shelf_data |
| NEW.59 | 80134d0c | 32 | engine/store.c:70 | static in shelf_open() | see its contract | |  |
| LUT | 80134d2c | 256 | engine/chip.c:18 | `static const uint32_t LUT[64]` |  |  | flash_start |
| PIECES | 80134e2c | 552 | engine/speed.c:70 | `static const struct` |  |  | speed_run |
| none.28 | 80135054 | 4 | engine/bootarea.c:46 or engine/bootarea.c:74 | static in program_ok() or boot_write() | see its contract | |  |
| P.17 | 80135058 | 280 | inside a function | a constant of its own | | |  |
| IN.16 | 80135170 | 76 | engine/drv.c:73 | static in v_pins() | see its contract | |  |
| G_.15 | 801351bc | 36 | inside a function | a constant of its own | | |  |
| X.14 | 801351e0 | 28 | engine/drv.c:78 | static in v_pins() | see its contract | |  |
| PIN | 801351fc | 57 | inside a function | a constant of its own | | |  |
| ROOM | 80135238 | 264 | engine/host.c:129 | `static const room_t ROOM[11]` | where the module of each place goes: its code (fast memory), its data (chip's memory; SDRAM). The modules are linked for these places; a place without memory of its own has size 0. The original table, but the reverbs have what drives and the cabinet do not need of the chip's memory (build/effects.py, rooms) | load |  |
| PIN.13 | 80135340 | 11 | engine/drv.c:106 or engine/drv.c:192 | static in v_adc_init() or audio_start() | see its contract | |  |
| ENC_AT | 8013534c | 16 | engine/panel.c:56 | `static const uint32_t ENC_AT[4]` | ---- the four knobs: a chip's counters, four steps to a click ---- |  | panel_start, turned_by |
| KEYMAP | 8013535c | 32 | engine/panel.c:29 | `static const uint8_t KEYMAP[32]` |  |  | said |
| AT.10 | 8013537c | 3 | engine/drv.c:172 or engine/drv.c:173 | static in codecs() | see its contract | |  |
| E.9 | 80135380 | 72 | engine/drv.c:168 | static in codecs() | see its contract | |  |
| LAST.8 | 801353c8 | 6 | inside a function | a constant of its own | | |  |
| AT.7 | 801353d0 | 3 | engine/drv.c:172 or engine/drv.c:173 | static in codecs() | see its contract | |  |
| B.6 | 801353d4 | 16 | inside a function | a constant of its own | | |  |
| A.5 | 801353e4 | 24 | engine/drv.c:170 or engine/state.c:165 | static in codecs() or old_layout() | see its contract | |  |
| f8.18 | 801353fc | 3 | engine/panel.c:80 | static in clock_tick() | see its contract | |  |
| MARK | 80135400 | 8 | engine/wire.c:6 | `static const uint8_t MARK[8]` |  |  | editor_push, frame |
| LAMP_BLOCK | 80135408 | 11 | ui/fw.h:13 | `__attribute__((unused)) static const uint8_t LAMP_BLOCK[11]` | colours of the lamps, for footswitches (engine/actions.c) and the same on the display (ui.c): 1 red, 2 green, 4 blue and their sums. By block; by footswitch function. A CTRL switch that is on shows the first block it switches |  | foot |
| LAMP_FOOT | 80135414 | 34 | ui/fw.h:13 | `__attribute__((unused)) static const uint8_t LAMP_BLOCK[11]` | colours of the lamps, for footswitches (engine/actions.c) and the same on the display (ui.c): 1 red, 2 green, 4 blue and their sums. By block; by footswitch function. A CTRL switch that is on shows the first block it switches |  | foot |
| JUMPS | 80135438 | 1,816 | engine/jumps.h:4 | `static const struct` | made by ../plugin/jumps_gen.py: for each effect the knobs that need the dip when a scene moves them (bit: place in the patch). An effect that is not here gets it for all. |  | sc_jumps |
| with.43 | 80135b50 | 16 | engine/actions.c:23 | static in feet() | see its contract | |  |
| DEVICE | 80135b60 | 18 | engine/usb.c:87 | `static const uint8_t DEVICE[18]` |  |  | describe |
| LEGACY | 80135b74 | 247 | engine/usb.c:92 | `static const uint8_t LEGACY[247]` | for programs that know nothing but stereo; without MIDI |  | describe |
| LAYOUT | 80135c6c | 437 | engine/usb.c:88 | `static const uint8_t LAYOUT[437]` |  |  | describe |
| QUALIFIER | 80135e24 | 10 | engine/usb.c:87 | `static const uint8_t DEVICE[18]` |  |  | describe |
| NAME | 80135e30 | 24 | engine/usb.c:95 | `static const char *const NAME[6]` |  |  | describe |
| R.20 | 80135e48 | 32 | engine/drv.c:39 or engine/editor.c:132 | static in v_cache() or record() | see its contract | |  |
| bytes.24 | 80135e68 | 16 | engine/wire.c:39 | static in editor_poll() | see its contract | |  |
| backlight.1 | 80135e78 | 8 | engine/boot.c:16 | static in data() | see its contract | |  |
| bank_of | 80135ef8 | 4 | ui/ui.c:169 | `static char bank_names[4][20]; static int bank_of` | footswitch n: its name and whether it is lit (2: neither) | bank_create, bank_read, feet_exit, home_create, home_run, reset_run, setup_turn, ui_register |  |
| pick_at | 80135efc | 4 | ui/ui.c:497 | `static int target, naming, at, picking; static char name[24]; static char pick[5][20]; static int pick_at` | ================ saving ================ | draw_save, reset_run, save_create, save_event, ui_register |  |
| a.10 | 80135f00 | 4 | engine/midi.c:58 or ui/more.c:175 or ui/more.c:312 | static in midi_drums() or draw_cal() or midi_leave() | see its contract | |  |
| pos | 80135f04 | 4 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | drums_block, drums_nudge, edit_create, edit_event, follow, go, ui_register | draw_edit, drums_beat, item, order_tell, pages, slot_here, turn |
| of.79 | 80135f08 | 4 | ui/ui.c:74 or ui/ui.c:208 or ui/ui.c:297 | static in capture_name() or meter_step() or empty_switch() | see its contract | |  |
| a.47 | 80135f0c | 4 | engine/midi.c:58 or ui/more.c:175 or ui/more.c:312 | static in midi_drums() or draw_cal() or midi_leave() | see its contract | |  |
| vu | 80135f10 | 48 | inside a function | a constant of its own | | |  |
| of.63 | 80135f40 | 4 | ui/ui.c:74 or ui/ui.c:208 or ui/ui.c:297 | static in capture_name() or meter_step() or empty_switch() | see its contract | |  |
| was.61 | 80135f44 | 4 | engine/actions.c:57 or ui/ui.c:237 or ui/ui.c:280 | static in act_run() or cpu_max_step() or draw_home() | see its contract | |  |
| was.74 | 80135f48 | 4 | engine/actions.c:57 or ui/ui.c:237 or ui/ui.c:280 | static in act_run() or cpu_max_step() or draw_home() | see its contract | |  |
| of.59 | 80135f4c | 4 | ui/ui.c:74 or ui/ui.c:208 or ui/ui.c:297 | static in capture_name() or meter_step() or empty_switch() | see its contract | |  |
| clean | 80135f50 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | forget, sweep | loop_init |
| e_last | 80135f54 | 1 | engine/frame.c:91 | `volatile uint32_t e_spare; volatile uint8_t e_last` |  | fx_select, patch_select, relief |  |
| rnd | 80135f58 | 4 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | rd |  |
| lp_dry | 80135f5c | 4 | engine/frame.c:111 | `static float lp_dry` |  | e_frame, loop_in |  |
| sc | 80135f60 | 2,732 | engine/scenes.c:12 | `static struct` |  | act_run, sc_drop, sc_keep, sc_tidy, scene_alike, scene_all_set, scene_copy, scene_full and 5 more | record, sc_many, sc_own, scene_all, scene_name, scene_name_set, scene_now, scene_owns and 2 more |
| guard_ | 80136a0c | 4 | engine/bootarea.c:17 | `static uint8_t boot_free; static uint32_t why_, guard_` | 1: the guard is down, flash_erase() and flash_write() may go there; the chip's bits as last seen; a checked boot loader waits for the user's key, and its sum | boot_guard | health_look |
| every | 80136a10 | 4 | engine/panel.c:10 | `static ev_t ev_[EVENTS]; static volatile uint32_t ev_in, ev_out; static bind_t local[128], common[256]; static` |  | screen_rate | ui_poll |
| awake | 80136a14 | 1 | engine/panel.c:31 | `static struct` | with, other: number + 1 | panel_scan |  |
| again.36 | 80136a15 | 1 | engine/actions.c:57 | static in act_run() | see its contract | |  |
| page.32 | 80136a18 | 4 | engine/actions.c:57 | static in act_run() | see its contract | |  |

## In the chip's code memory

3 pieces, 80 bytes

| Name | Address | Bytes | Where | Declared as | What | Written by | Read by |
|---|---|---|---|---|---|---|---|
| R.65 | 00014d40 | 72 | engine/drv.c:39 or engine/editor.c:132 | static in v_cache() or record() | see its contract | |  |
| P528.64 | 00014d88 | 4 | engine/drv.c:57 | static in v_clocks() | see its contract | |  |
| P480.63 | 00014d8c | 4 | inside a function | a constant of its own | | |  |

## Work memory (cleared at the start)

288 pieces, 600,286 bytes

| Name | Address | Bytes | Where | Declared as | What | Written by | Read by |
|---|---|---|---|---|---|---|---|
| fb | 81320000 | 4 | ui/gfx.h:6 | `static uint32_t *fb;` |  | frame, round_box | box, ring, text |
| back | 81320004 | 4 | ui/ui.c:50 | `static uint32_t H[2][64]; static int drawing, dirty, back, shown;` | shown: the frame buffer on the display | frame | cell, draw_check, page |
| drawing | 81320008 | 4 | ui/ui.c:50 | `static uint32_t H[2][64]; static int drawing, dirty, back, shown;` | shown: the frame buffer on the display | frame | cell |
| dirty | 8132000c | 4 | ui/ui.c:50 | `static uint32_t H[2][64]; static int drawing, dirty, back, shown;` | shown: the frame buffer on the display | cell, frame |  |
| H | 81320010 | 512 | ui/ui.c:50 | `static uint32_t H[2][64]; static int drawing, dirty, back, shown;` | shown: the frame buffer on the display | cell, enter, meter_draw, page |  |
| pal_ | 81320210 | 4 | ui/ui.c:18 | `static int pal_;` |  | frame | page |
| gb | 81320214 | 4 | ui/more.c:124 | `static int gb; static float gs[31];` | parameters of the firmware: low cut 1 freq, 2 Q; low shelf 3 switch, 4 freq, 5 Q, 6 gain; bands 7 + 4 n: switch, freq, Q, gain; high shelf 23 switch, 24 freq, 25 Q, 26 gain; high cut 28 freq, 29 Q; 30 level | geq_create, geq_event | draw_geq, geq_item |
| ck | 81320218 | 96 | engine/midi.c:33 | `static struct` |  | check_create, check_event, tick | draw_check, line |
| name | 81320278 | 24 | ui/ui.c:497 | `static int target, naming, at, picking; static char name[24]; static char pick[5][20]; static int pick_at` | ================ saving ================ | item, item_knob, name_start, save_event, setup_item, store | dial, draw_drums, draw_home, draw_loop, draw_save, draw_tuner, item_draw, item_hash and 2 more |
| at | 81320290 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | act_run, begin, boot_write, clock_phase, codecs, commands, defaults, drums_block and 26 more | act_event, boot_sector, draw_save, drums_nudge, entry_at, exp_tell, flash_erase, job and 20 more |
| picking | 81320294 | 4 | ui/ui.c:497 | `static int target, naming, at, picking; static char name[24]; static char pick[5][20]; static int pick_at` | ================ saving ================ | draw_save, name_start, save_event |  |
| naming | 81320298 | 4 | ui/ui.c:497 | `static int target, naming, at, picking; static char name[24]; static char pick[5][20]; static int pick_at` | ================ saving ================ | name_start, save_create, save_event | draw_save |
| engine_was | 8132029c | 4 | ui/ui.c:463 | `static int cur, carry, origin, engine_was;` | ================ moving blocks ================ | move_create | move_exit |
| cur | 813202a0 | 4 | ui/ui.c:463 | `static int cur, carry, origin, engine_was;` | ================ moving blocks ================ | move_create, move_event | draw_move, tabs_draw |
| carry | 813202a4 | 4 | ui/ui.c:463 | `static int cur, carry, origin, engine_was;` | ================ moving blocks ================ | draw_move, move_create, move_event |  |
| origin | 813202a8 | 4 | ui/ui.c:463 | `static int cur, carry, origin, engine_was;` | ================ moving blocks ================ | move_event |  |
| buf.50 | 813202b0 | 20 | ui/ui.c:516 | static in store() | see its contract | |  |
| target | 813202c4 | 4 | ui/ui.c:497 | `static int target, naming, at, picking; static char name[24]; static char pick[5][20]; static int pick_at` | ================ saving ================ | save_create, save_event | draw_save, store |
| t_engine | 813202c8 | 4 | ui/ui.c:564 | `static tset_t ts; static tone_t tn; static int t_ok, t_engine, t_led; static float cents; static int hush;` |  | tuner_create | tuner_exit |
| spg | 813202cc | 4 | ui/more.c:32 | `static int spg, cal_pedal;` |  | setup_create, setup_event | draw_setup, setup_item, setup_turn |
| cal_pedal | 813202d0 | 4 | ui/more.c:32 | `static int spg, cal_pedal;` |  | setup_turn | cal_create, cal_event, draw_cal, setup_item |
| fask | 813202d4 | 4 | ui/more.c:92 | `static int fsel, fask;` | 0..7 switches, 8..11 pairs, 12 reset of the set | feet_create, feet_event | draw_feet |
| fsel | 813202d8 | 4 | ui/more.c:92 | `static int fsel, fask;` | 0..7 switches, 8..11 pairs, 12 reset of the set | feet_create, feet_event | draw_feet |
| cnow | 813202dc | 4 | ui/more.c:173 | `static int cstep, cok, cnow, cheel, ctoe, cstrong;` | ================ calibrating a pedal ================ | cal_create, cal_event | draw_cal |
| cstep | 813202e0 | 4 | ui/more.c:173 | `static int cstep, cok, cnow, cheel, ctoe, cstrong;` | ================ calibrating a pedal ================ | cal_create, cal_event | draw_cal |
| cheel | 813202e4 | 4 | ui/more.c:173 | `static int cstep, cok, cnow, cheel, ctoe, cstrong;` | ================ calibrating a pedal ================ | cal_create, cal_event |  |
| ctoe | 813202e8 | 4 | ui/more.c:173 | `static int cstep, cok, cnow, cheel, ctoe, cstrong;` | ================ calibrating a pedal ================ | cal_create, cal_event |  |
| cstrong | 813202ec | 4 | ui/more.c:173 | `static int cstep, cok, cnow, cheel, ctoe, cstrong;` | ================ calibrating a pedal ================ | cal_create, cal_event |  |
| cok | 813202f0 | 4 | ui/more.c:173 | `static int cstep, cok, cnow, cheel, ctoe, cstrong;` | ================ calibrating a pedal ================ | cal_event | draw_cal |
| rstate | 813202f4 | 4 | ui/more.c:194 | `static int rsel, rstate, ryes, rdone; static float rvol;` | state 0 choose, 1 sure?, 2 at work, 3 done | reset_create, reset_event, reset_run | draw_reset |
| rvol | 813202f8 | 4 | ui/more.c:194 | `static int rsel, rstate, ryes, rdone; static float rvol;` | state 0 choose, 1 sure?, 2 at work, 3 done | reset_event | reset_run |
| rsel | 813202fc | 4 | ui/more.c:194 | `static int rsel, rstate, ryes, rdone; static float rvol;` | state 0 choose, 1 sure?, 2 at work, 3 done | reset_create, reset_event | draw_reset |
| ryes | 81320300 | 4 | ui/more.c:194 | `static int rsel, rstate, ryes, rdone; static float rvol;` | state 0 choose, 1 sure?, 2 at work, 3 done | reset_create, reset_event | draw_reset |
| rdone | 81320304 | 4 | ui/more.c:194 | `static int rsel, rstate, ryes, rdone; static float rvol;` | state 0 choose, 1 sure?, 2 at work, 3 done | reset_event, reset_run | draw_reset |
| lpage | 81320308 | 4 | ui/more.c:241 | `static int lpage, lwas, ltempo, ldrum, lclear;` |  | loop_create, loop_event | loop_item |
| lwas | 8132030c | 4 | ui/more.c:241 | `static int lpage, lwas, ltempo, ldrum, lclear;` |  | loop_create, loop_event, loop_lamps |  |
| lclear | 81320310 | 4 | ui/more.c:241 | `static int lpage, lwas, ltempo, ldrum, lclear;` |  | loop_create, loop_event, loop_lamps |  |
| mexp | 81320314 | 4 | ui/more.c:299 | `static int mpage, mmsg, mexp;` | ================ MIDI control of other devices ================ | midi_create, midi_event | midi_exit |
| svol | 81320318 | 4 | ui/more.c:331 | `static uint32_t st0; static float svol; static int slit;` | ================ start picture ================ | start_create, start_event | start_exit |
| bt_state | 8132031c | 4 | ui/check.c:40 | `static int bt_state;` | 0 asks, 1 writes, 2 done, else 2 + the answer of boot_go() | boot_create, boot_event, boot_run | draw_boot |
| bank_names | 81320320 | 80 | ui/ui.c:169 | `static char bank_names[4][20]; static int bank_of` | footswitch n: its name and whether it is lit (2: neither) | bank_read | draw_bank, foot |
| mpage | 81320370 | 4 | ui/more.c:299 | `static int mpage, mmsg, mexp;` | ================ MIDI control of other devices ================ | midi_create, midi_event | draw_midi |
| mmsg | 81320374 | 4 | ui/more.c:299 | `static int mpage, mmsg, mexp;` | ================ MIDI control of other devices ================ | midi_create, midi_event | draw_midi |
| here | 81320378 | 4 | ui/ui.c:318 | `static int here;` | the block being edited; a new patch may have it in another place | edit_create, edit_event, go | follow, slot_here |
| lsel | 8132037c | 4 | ui/ui.c:315 | `static int lsel, ln, lgroup, ltop; static uint8_t lidx[255];` |  | edit_event, list_fill | draw_list |
| ln | 81320380 | 4 | ui/ui.c:315 | `static int lsel, ln, lgroup, ltop; static uint8_t lidx[255];` |  | list_fill | draw_list, edit_event, list_sort |
| lgroup | 81320384 | 4 | ui/ui.c:315 | `static int lsel, ln, lgroup, ltop; static uint8_t lidx[255];` |  | edit_event, list_open | draw_list, list_fill |
| lidx | 81320388 | 255 | ui/ui.c:315 | `static int lsel, ln, lgroup, ltop; static uint8_t lidx[255];` |  | edit_event, list_fill, list_sort | draw_list |
| ltop | 81320488 | 4 | ui/ui.c:315 | `static int lsel, ln, lgroup, ltop; static uint8_t lidx[255];` |  | draw_list, list_fill |  |
| ts | 8132048c | 4 | ui/ui.c:564 | `static tset_t ts; static tone_t tn; static int t_ok, t_engine, t_led; static float cents; static int hush;` |  | tuner_create, tuner_event, tuner_run | draw_tuner, t_leds, t_ref |
| pg | 81320490 | 4 | ui/ui.c:314 | `static int pos` | ================ editing: the patch's own page (place 0), then the eleven blocks in the order of the chain ================ | draw_edit, edit_create, edit_event, follow, go | item, turn |
| listing | 81320494 | 4 | ui/ui.c:314 | `static int pos` | ================ editing: the patch's own page (place 0), then the eleven blocks in the order of the chain ================ | edit_create, edit_event, list_open | draw_edit |
| ton | 81320498 | 4 | ui/ui.c:59 | `static char tt[24], tv[24]; static uint32_t tend; static int ton;` | ---- the message at the top: a knob outside this screen was turned ---- | edit_create, edit_event, home_create, home_event, tick, toast | draw_edit, draw_home |
| screen_event | 8132049c | 4 | ui/ui.c:114 | `static handler_t screen_event; static int all_adc;` | all_adc: this screen also wants the volume knob and the pedals | closes, enter | on_event |
| all_adc | 813204a0 | 4 | ui/ui.c:114 | `static handler_t screen_event; static int all_adc;` | all_adc: this screen also wants the volume knob and the pedals | cal_create, check_create, enter, midi_create, reset_create, save_create, start_create | on_event |
| pressed | 813204a4 | 4 | ui/ui.c:112 | `static bind_t binds[128]; static int nbinds; static uint32_t pressed;` | keys pressed since the screen came up | enter, on_event |  |
| nbinds | 813204a8 | 4 | ui/ui.c:112 | `static bind_t binds[128]; static int nbinds; static uint32_t pressed;` | keys pressed since the screen came up | bind, bind_all | enter |
| binds | 813204ac | 1,024 | ui/ui.c:112 | `static bind_t binds[128]; static int nbinds; static uint32_t pressed;` | keys pressed since the screen came up | bind | enter |
| tv | 813208ac | 24 | ui/ui.c:59 | `static char tt[24], tv[24]; static uint32_t tend; static int ton;` | ---- the message at the top: a knob outside this screen was turned ---- |  | draw_edit, draw_home, toast, toast_draw |
| tt | 813208c4 | 24 | ui/ui.c:59 | `static char tt[24], tv[24]; static uint32_t tend; static int ton;` | ---- the message at the top: a knob outside this screen was turned ---- |  | draw_edit, draw_home, toast, toast_draw |
| nm.77 | 813208dc | 24 | engine/tuner.c:67 or ui/ui.c:74 | static in e_tuner() or capture_name() | see its contract | |  |
| until.78 | 813208f4 | 4 | ui/ui.c:74 | static in capture_name() | see its contract | |  |
| tend | 813208f8 | 4 | ui/ui.c:59 | `static char tt[24], tv[24]; static uint32_t tend; static int ton;` | ---- the message at the top: a knob outside this screen was turned ---- | toast | tick |
| sel_ctrl | 813208fc | 4 | ui/ui.c:314 | `static int pos` | ================ editing: the patch's own page (place 0), then the eleven blocks in the order of the chain ================ | edit_event, turn | draw_edit, item |
| sel_block | 81320900 | 4 | ui/ui.c:314 | `static int pos` | ================ editing: the patch's own page (place 0), then the eleven blocks in the order of the chain ================ | turn | draw_edit, item |
| sel_exp | 81320904 | 4 | ui/ui.c:314 | `static int pos` | ================ editing: the patch's own page (place 0), then the eleven blocks in the order of the chain ================ | turn | item |
| shown | 81320908 | 4 | engine/midi.c:33 | `static struct` |  | frame, tick |  |
| hl | 8132090c | 40 | ui/check.c:7 | `static struct` |  | boot_create, check_create, check_run | draw_boot, draw_check |
| bank | 81320934 | 4 | ui/ui.c:535 | `static int bank;` | ================ banks ================ | bank_create, bank_step | bank_event, draw_bank |
| gs | 81320938 | 124 | ui/more.c:124 | `static int gb; static float gs[31];` | parameters of the firmware: low cut 1 freq, 2 Q; low shelf 3 switch, 4 freq, 5 Q, 6 gain; bands 7 + 4 n: switch, freq, Q, gain; high shelf 23 switch, 24 freq, 25 Q, 26 gain; high cut 28 freq, 29 Q; 30 level | curve, draw_geq |  |
| high | 813209b4 | 11 | ui/ui.c:619 | `static uint8_t high[11];` | the dearest block of each effect since the screen came up, per cent: that is what breaks the sound, the usual cost says little | over_create, over_run | draw_over, over_cost |
| ldrum | 813209c0 | 4 | ui/more.c:241 | `static int lpage, lwas, ltempo, ldrum, lclear;` |  | loop_create, loop_lamps |  |
| ltempo | 813209c4 | 4 | ui/more.c:241 | `static int lpage, lwas, ltempo, ldrum, lclear;` |  | loop_create, loop_lamps |  |
| ck_t | 813209c8 | 4 | ui/check.c:7 | `static struct` |  | check_create | check_run |
| ck_lamp | 813209cc | 4 | ui/check.c:7 | `static struct` |  | check_create, check_run | draw_check |
| t_ok | 813209d0 | 4 | ui/ui.c:564 | `static tset_t ts; static tone_t tn; static int t_ok, t_engine, t_led; static float cents; static int hush;` |  | tuner_create, tuner_run | draw_tuner, strobe_step |
| t_led | 813209d4 | 4 | ui/ui.c:564 | `static tset_t ts; static tone_t tn; static int t_ok, t_engine, t_led; static float cents; static int hush;` |  | t_leds, tuner_create |  |
| hush | 813209d8 | 4 | ui/ui.c:564 | `static tset_t ts; static tone_t tn; static int t_ok, t_engine, t_led; static float cents; static int hush;` |  | tuner_create, tuner_run |  |
| cents | 813209dc | 4 | ui/ui.c:564 | `static tset_t ts; static tone_t tn; static int t_ok, t_engine, t_led; static float cents; static int hush;` |  | tuner_create, tuner_run | draw_tuner, strobe_step |
| slide | 813209e0 | 4 | ui/ui.c:570 | `static float slide; static uint32_t slide_at;` | the strobe: how far its bands have moved, in points | strobe_step, tuner_create | draw_tuner, strobe_draw |
| slide_at | 813209e4 | 4 | ui/ui.c:570 | `static float slide; static uint32_t slide_at;` | the strobe: how far its bands have moved, in points | strobe_step, tuner_create |  |
| slit | 813209e8 | 4 | ui/more.c:331 | `static uint32_t st0; static float svol; static int slit;` | ================ start picture ================ | start_create, start_run | draw_start |
| was.62 | 813209ec | 8 | engine/actions.c:57 or ui/ui.c:237 or ui/ui.c:280 | static in act_run() or cpu_max_step() or draw_home() | see its contract | |  |
| drums.65 | 813209f4 | 4 | ui/ui.c:301 | static in tick() | see its contract | |  |
| told.64 | 813209f8 | 4 | engine/bootarea.c:40 or ui/ui.c:301 | static in boot_up() or tick() | see its contract | |  |
| cpu_avg | 813209fc | 4 | ui/ui.c:98 | `static float cpu_avg;` | slow average of the audio load in percent | cpu_step, ui_register | cpu |
| from.60 | 81320a00 | 4 | engine/actions.c:50 or ui/ui.c:237 | static in act_event() or cpu_max_step() | see its contract | |  |
| s.68 | 81320a04 | 4 | engine/wire.c:35 or ui/more.c:69 or ui/ui.c:100 | static in editor_poll() or setup_turn() or cpu() | see its contract | |  |
| cpu_max | 81320a08 | 4 | ui/ui.c:236 | `static int cpu_max, cpu_all;` | the longest block since this patch came up; loading it (half a second) does not count; and the longest since the pedal came on | cpu_max_step | head_right |
| cpu_all | 81320a0c | 4 | ui/ui.c:236 | `static int cpu_max, cpu_all;` | the longest block since this patch came up; loading it (half a second) does not count; and the longest since the pedal came on | cpu_max_step | head_right |
| shown_.0 | 81320a10 | 4 | ui/check.c:54 | static in boot_run() | see its contract | |  |
| pick | 81320a14 | 100 | ui/ui.c:497 | `static int target, naming, at, picking; static char name[24]; static char pick[5][20]; static int pick_at` | ================ saving ================ | draw_save |  |
| hue | 81320a78 | 4 | ui/ui.c:171 | `static int hue;` | colour of the footswitch foot() was asked about, as its lamp | foot | feet |
| tn | 81320a7c | 8 | ui/ui.c:564 | `static tset_t ts; static tone_t tn; static int t_ok, t_engine, t_led; static float cents; static int hush;` |  | draw_tuner, tuner_run |  |
| t.52 | 81320a84 | 60 | engine/actions.c:89 or engine/bootarea.c:19 or engine/state.c:166 | static in act_register() or crc32() or old_layout() | see its contract | |  |
| next.73 | 81320ac0 | 20 | ui/ui.c:280 | static in draw_home() | see its contract | |  |
| was.76 | 81320ad4 | 4 | engine/actions.c:57 or ui/ui.c:237 or ui/ui.c:280 | static in act_run() or cpu_max_step() or draw_home() | see its contract | |  |
| m_was | 81320ad8 | 4 | inside a function | a constant of its own | | |  |
| st0 | 81320adc | 4 | ui/more.c:331 | `static uint32_t st0; static float svol; static int slit;` | ================ start picture ================ | start_create | start_run |
| key.58 | 81320ae0 | 5,100 | ui/ui.c:367 | static in list_sort() | see its contract | |  |
| alive | 81321ed0 | 256 | engine/looper.c:9 | `static int pass_left, first_of, join[SLOTS]; static int8_t ex[UNITS]; static uint8_t tag[UNITS] __attribute__(` |  | forget, new_pass, store | fetch |
| count | 81321fd0 | 1,024 | engine/looper.c:9 | `static int pass_left, first_of, join[SLOTS]; static int8_t ex[UNITS]; static uint8_t tag[UNITS] __attribute__(` |  | forget, retag | new_pass |
| pass | 813223d0 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | forget, new_pass | end_over, store |
| all | 813223d4 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | act_run, draw_feet, draw_list, draw_over, editor_push, equalise, forget, frame and 4 more | fetch, loop_layers, scene_alike, scene_all, scene_all_set, scene_turned, step_on |
| live | 813223d8 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | end_over, forget, new_pass, step_back, step_on | fetch, loop_layers, store |
| slot_of | 813223dc | 32 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | forget, new_pass | store |
| lay_g | 813223fc | 32 | engine/looper.c:11 | `static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static ` |  | fetch, forget, new_pass |  |
| loud | 8132241c | 4 | engine/looper.c:11 | `static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static ` |  | new_pass, store | e_loop, hit |
| pass_left | 81322420 | 4 | engine/looper.c:9 | `static int pass_left, first_of, join[SLOTS]; static int8_t ex[UNITS]; static uint8_t tag[UNITS] __attribute__(` |  | e_loop, end_over, new_pass |  |
| L | 81322424 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | begin, draw_check, e_loop, finish, item_draw | commands, end_over, new_pass, spu |
| slots | 81322428 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | begin, finish | fetch, new_pass |
| hist | 81322430 | 32 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | new_pass | fetch, store |
| join | 81322450 | 32 | engine/looper.c:9 | `static int pass_left, first_of, join[SLOTS]; static int8_t ex[UNITS]; static uint8_t tag[UNITS] __attribute__(` |  | end_over, new_pass, step_on | loop_layers, step_back |
| nsdf | 81322470 | 904 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner | between |
| sw | 813227f8 | 22 | engine/frame.c:74 | `static struct` | bit n: block n lets its echoes ring when it goes off (its Trail knob; host.c) | dipping, e_frame, effect, switching, window |  |
| e_rings | 81322810 | 4 | engine/frame.c:74 | `static struct` | bit n: block n lets its echoes ring when it goes off (its Trail knob; host.c) | rings | dipping, effect |
| e_dip | 81322814 | 4 | engine/frame.c:82 | `volatile uint32_t e_dip; static uint32_t dips; static struct` | A scene moves knobs of an effect that is on, and they are of the kind that clicks (scenes.c, jumps.h): two blocks down to silence, then the new values, two blocks for what that stirs up inside, four blocks up again, 12 ms in all. Only this effect; echoes behind it ring on. Values wait in G.p until then | dipping, e_frame, scene_set | effect |
| dp | 81322818 | 88 | engine/frame.c:82 | `volatile uint32_t e_dip; static uint32_t dips; static struct` | A scene moves knobs of an effect that is on, and they are of the kind that clicks (scenes.c, jumps.h): two blocks down to silence, then the new values, two blocks for what that stirs up inside, four blocks up again, 12 ms in all. Only this effect; echoes behind it ring on. Values wait in G.p until then | dipping, e_frame |  |
| dips | 81322870 | 4 | engine/frame.c:82 | `volatile uint32_t e_dip; static uint32_t dips; static struct` | A scene moves knobs of an effect that is on, and they are of the kind that clicks (scenes.c, jumps.h): two blocks down to silence, then the new values, two blocks for what that stirs up inside, four blocks up again, 12 ms in all. Only this effect; echoes behind it ring on. Values wait in G.p until then | dipping, e_frame | effect |
| e_cost | 81322874 | 44 | engine/frame.c:92 | `volatile float e_cost[11]; volatile uint32_t e_cost_top[11]; static volatile uint32_t cost_peak[11];` | what each effect takes, in cycles of the core: a mean over some 30 blocks, and the most since the editor asked | effect, relief | record |
| e_spare | 813228a0 | 4 | engine/frame.c:91 | `volatile uint32_t e_spare; volatile uint8_t e_last` |  | relief | act_run, effect |
| e_cost_top | 813228a4 | 44 | engine/frame.c:92 | `volatile float e_cost[11]; volatile uint32_t e_cost_top[11]; static volatile uint32_t cost_peak[11];` | what each effect takes, in cycles of the core: a mean over some 30 blocks, and the most since the editor asked | effect, record |  |
| cost_peak | 813228d0 | 44 | engine/frame.c:92 | `volatile float e_cost[11]; volatile uint32_t e_cost_top[11]; static volatile uint32_t cost_peak[11];` | what each effect takes, in cycles of the core: a mean over some 30 blocks, and the most since the editor asked | effect, peak_take |  |
| e_busy | 813228fc | 4 | engine/frame.c:91 | `volatile uint32_t e_spare; volatile uint8_t e_last` |  | relief |  |
| at.3 | 81322900 | 4 | engine/actions.c:50 or engine/actions.c:57 or engine/frame.c:47 | static in act_event() or act_run() or equalise() | see its contract | |  |
| ph.2 | 81322904 | 12 | engine/frame.c:122 | static in pretend() | see its contract | |  |
| V | 81322910 | 1,456 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | drums_block, hit |  |
| turn | 81322ec0 | 48 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | boot_entry, boot_sector, boot_write, equalise, hit, log_open, log_write | edit_event |
| ch | 81322ef0 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | begin, whole | call_old, commands, draw_midi, e_loop, fetch, finish, full, midi_event and 7 more |
| got | 81322ef4 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | begin, e_loop | commands, finish |
| tail | 81322ef8 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | begin, e_loop, finish, loop_init |  |
| at | 81322efc | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | act_run, begin, boot_write, clock_phase, codecs, commands, defaults, drums_block and 26 more | act_event, boot_sector, draw_save, drums_nudge, entry_at, exp_tell, flash_erase, job and 20 more |
| close_at | 81322f00 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | begin, commands, e_loop, finish, loop_pending |  |
| writing | 81322f04 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | commands, e_loop, finish |  |
| rec_g | 81322f08 | 4 | engine/looper.c:11 | `static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static ` |  | commands, e_loop, finish |  |
| rev | 81322f0c | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | latch | commands, e_loop, finish |
| half | 81322f10 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | enter_, latch, left, strobe_draw, v_pwm | e_loop |
| play_g | 81322f14 | 4 | engine/looper.c:11 | `static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static ` |  | commands, e_loop, finish |  |
| stop_after | 81322f18 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | begin, commands, e_loop, finish |  |
| synced | 81322f1c | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | begin, commands, finish | e_loop, knob_max, knob_min, knob_step, knob_words |
| state | 81322f20 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | act_run, commands, e_loop, log_write, loop_init, to | enter_, entry, log_erase, log_open, loop_pending, made, usb_fresh, usb_standard |
| blk | 81322f24 | 4 | engine/midi.c:17 | `static volatile uint32_t blk, blk_at;` | time in cycles of 600 MHz: audio blocks, and the system timer (24 bits, counting down) since the last one | clock_block | cycles |
| blk_at | 81322f28 | 4 | engine/midi.c:17 | `static volatile uint32_t blk, blk_at;` | time in cycles of 600 MHz: audio blocks, and the system timer (24 bits, counting down) since the last one | clock_block | cycles |
| ck | 81322f2c | 400 | engine/midi.c:33 | `static struct` |  | check_create, check_event, tick | draw_check, line |
| e_run | 813230bc | 4 | engine/midi.c:33 | `static struct` |  | system_ | clock_phase, midi_drums, tick |
| e_tick | 813230c0 | 4 | engine/midi.c:33 | `static struct` |  | system_, tick | clock_phase |
| e_clock_bpm | 813230c4 | 4 | engine/midi.c:33 | `static struct` |  | clock_fine, tick | clock_phase |
| e_tick_t | 813230c8 | 4 | engine/midi.c:33 | `static struct` |  | tick | clock_fine, clock_phase |
| shown | 813230cc | 4 | engine/midi.c:33 | `static struct` |  | frame, tick |  |
| was | 813230d0 | 4 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | act_run, boot_guard, cpu_max_step, draw_home, drums_block, empty_switch, enter_, home_run and 5 more | dipping, drums_beat, drums_nudge, e_frame, effect, switching, v_unlock |
| pos | 813230d8 | 8 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | drums_block, drums_nudge, edit_create, edit_event, follow, go, ui_register | draw_edit, drums_beat, item, order_tell, pages, slot_here, turn |
| phase0 | 813230e0 | 8 | engine/looper.c:11 | `static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static ` |  | begin, commands, e_loop |  |
| pre_at | 813230e8 | 4 | engine/looper.c:11 | `static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static ` |  | e_loop | begin |
| pre | 813230ec | 1,024 | engine/looper.c:11 | `static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static ` |  | e_loop | begin |
| meter | 813234ec | 4 | engine/frame.c:25 | `static band_t band[8]; static float eq_out, meter; volatile float e_peak; volatile uint8_t e_over; volatile ui` | for the meter: highest sample of left and right together since the display last took it, 1 is the converters' end with Master all the way up; and whether one side went over it | outputs |  |
| f | 813234f0 | 80 | engine/frame.c:23 | `static struct` |  | act_run, bank_event, boot_may, bound, card, closes, ctrl_of, draw_bank and 45 more | act, act_event, bf, chip, clock_fine, common_run, cpu_step, curve and 40 more |
| e_peak | 81323540 | 4 | engine/frame.c:25 | `static band_t band[8]; static float eq_out, meter; volatile float e_peak; volatile uint8_t e_over; volatile ui` | for the meter: highest sample of left and right together since the display last took it, 1 is the converters' end with Master all the way up; and whether one side went over it | level_take, outputs |  |
| e_out_top | 81323544 | 4 | engine/frame.c:25 | `static band_t band[8]; static float eq_out, meter; volatile float e_peak; volatile uint8_t e_over; volatile ui` | for the meter: highest sample of left and right together since the display last took it, 1 is the converters' end with Master all the way up; and whether one side went over it | outputs, record |  |
| e_out_over | 81323548 | 1 | engine/frame.c:25 | `static band_t band[8]; static float eq_out, meter; volatile float e_peak; volatile uint8_t e_over; volatile ui` | for the meter: highest sample of left and right together since the display last took it, 1 is the converters' end with Master all the way up; and whether one side went over it | outputs, record |  |
| e_over | 81323549 | 1 | engine/frame.c:25 | `static band_t band[8]; static float eq_out, meter; volatile float e_peak; volatile uint8_t e_over; volatile ui` | for the meter: highest sample of left and right together since the display last took it, 1 is the converters' end with Master all the way up; and whether one side went over it | outputs, over_take |  |
| e_in_top | 8132354c | 4 | engine/bootarea.c:85 | `extern volatile uint32_t e_in_top; static uint8_t cable_on; static int cable_sent, cable_back; static uint32_t` |  | health_step, inputs, record |  |
| e_in_peak | 81323550 | 4 | engine/frame.c:25 | `static band_t band[8]; static float eq_out, meter; volatile float e_peak; volatile uint8_t e_over; volatile ui` | for the meter: highest sample of left and right together since the display last took it, 1 is the converters' end with Master all the way up; and whether one side went over it | input_take, inputs |  |
| band | 81323554 | 640 | engine/frame.c:25 | `static band_t band[8]; static float eq_out, meter; volatile float e_peak; volatile uint8_t e_over; volatile ui` | for the meter: highest sample of left and right together since the display last took it, 1 is the converters' end with Master all the way up; and whether one side went over it | equalise |  |
| eq_out | 813237d4 | 4 | engine/frame.c:25 | `static band_t band[8]; static float eq_out, meter; volatile float e_peak; volatile uint8_t e_over; volatile ui` | for the meter: highest sample of left and right together since the display last took it, 1 is the converters' end with Master all the way up; and whether one side went over it | e_frame, equalise |  |
| steps | 813237d8 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | loop_step | commands, drums_block, loop_init |
| seen | 813237dc | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | commands, loop_init |  |
| bar | 813237e0 | 4 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | drums_block, meter_draw, meter_step, pretend | drums_nudge |
| next | 813237e4 | 4 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | draw_home, drums_block, drums_nudge, usb_go | usb_close, usb_open, v_usb_mode |
| line8 | 813237e8 | 640 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  |  | e_tuner |
| dc_x | 81323a68 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner |  |
| dc_y | 81323a6c | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner |  |
| dc2_x | 81323a70 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner |  |
| dc2_y | 81323a74 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner |  |
| xn | 81323a78 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner |  |
| step | 81323a7c | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | drums_block, e_tuner | geq_step, knob_range, knob_step |
| base | 81323a80 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | draw_list, e_tuner, flash_start | v_enc_at, v_enc_init, v_enc_load, v_flexspi |
| energy | 81323a88 | 8 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner |  |
| valid | 81323a90 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner |  |
| w0 | 81323a98 | 8 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner |  |
| fn | 81323aa0 | 4 | engine/tuner.c:20 | `static float ph[3]; static int fn, fd;` | phases of the three windows, their length and distance | draw_geq, e_tuner | bind, find, v_gpt_go, v_pit_go |
| fd | 81323aa4 | 4 | engine/tuner.c:20 | `static float ph[3]; static int fn, fd;` | phases of the three windows, their length and distance | e_tuner |  |
| last_n | 81323aa8 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner | window |
| ph | 81323aac | 12 | engine/tuner.c:20 | `static float ph[3]; static int fn, fd;` | phases of the three windows, their length and distance | pretend, window | e_tuner |
| good | 81323ab8 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | draw_tuner, e_tuner, result | fact |
| prev | 81323abc | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | result |  |
| bad | 81323ac0 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | boot_guard, result |  |
| show | 81323ac4 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | result | act, act_event, bank, control, e_tuner, switched |
| silent | 81323ac8 | 4 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | e_tuner, result |  |
| now | 81323acc | 12 | engine/tuner.c:7 | `static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double` |  | draw_list, draw_save, e_tuner, equalise, list_fill, panel_scan, scenes_pack | chosen, data, design, engine_apply, fx_now, fx_select, knob_put, patch_select and 13 more |
| bar_style | 81323ad8 | 4 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | drums_block |  |
| ramp | 81323adc | 4 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | drums_block |  |
| env | 81323ae0 | 4 | engine/looper.c:11 | `static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static ` |  | e_loop |  |
| first_of | 81323ae4 | 4 | engine/looper.c:9 | `static int pass_left, first_of, join[SLOTS]; static int8_t ex[UNITS]; static uint8_t tag[UNITS] __attribute__(` |  | commands, e_loop | end_over |
| after_fade | 81323ae8 | 4 | engine/looper.c:10 | `static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of` |  | commands, e_loop |  |
| up | 81323aec | 256 | engine/looper.c:11 | `static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static ` |  | e_frame, e_loop, geq_turns, outputs, v_enc_at | arrow, v_usb_mode, v_usb_out |
| dn | 81323bec | 256 | engine/looper.c:11 | `static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static ` |  | e_loop |  |
| rx | 81323cec | 12 | engine/midi.c:67 | `static struct` |  | e_midi |  |
| lp_wet | 81323cf8 | 4 | engine/frame.c:111 | `static float lp_dry` |  | e_frame, loop_in |  |
| e_try | 81323cfc | 4 | engine/frame.c:120 | `volatile uint32_t e_try;` | A guitar for measuring: while e_try counts down, plucked chords take the input's place and nothing leaves the pedal. The editor asks for it again and again (0x3008); without that it ends after three seconds | e_frame, record |  |
| x | 81323d00 | 16,384 | engine/state.c:9 | `void exp1_page_set(int page); void exp_page_apply(float x, int page);` |  | add, add_ramp, begin, bf, box, card, defaults, dipping and 44 more | absf, act_event, arrow, aside, before, bq, chip, e_tuner and 24 more |
| tag | 81327d00 | 248,064 | engine/looper.c:9 | `static int pass_left, first_of, join[SLOTS]; static int8_t ex[UNITS]; static uint8_t tag[UNITS] __attribute__(` |  | retag | fetch, finish, store, sweep |
| ex | 81364600 | 248,064 | engine/looper.c:9 | `static int pass_left, first_of, join[SLOTS]; static int8_t ex[UNITS]; static uint8_t tag[UNITS] __attribute__(` |  | put | add, add_ramp |
| t.30 | 813a0f00 | 1,024 | engine/actions.c:89 or engine/bootarea.c:19 or engine/state.c:166 | static in act_register() or crc32() or old_layout() | see its contract | |  |
| out_ | 813a1300 | 4 | engine/editor.c:13 | `static uint8_t *out_; static uint8_t reply_[0x640];` |  | b1, begin, patch_block, record, send |  |
| us | 813a1304 | 136 | engine/usb.c:19 | `static struct` |  | irq_usb, midi_ready, midi_sent, usb_close, usb_fresh, usb_go, usb_open, usb_request and 6 more | describe, sit, usb_answer, usb_gains, usb_sound_in, usb_sound_out, v_gpt_go, v_pit_go |
| t.53 | 813a138c | 976 | engine/actions.c:89 or engine/bootarea.c:19 or engine/state.c:166 | static in act_register() or crc32() or old_layout() | see its contract | |  |
| reply_ | 813a175c | 1,600 | engine/editor.c:13 | `static uint8_t *out_; static uint8_t reply_[0x640];` |  |  | begin, send |
| hush_ | 813a1d9c | 4 | engine/host.c:72 | `void wah_gone(void); static int hush_;` | a knob the editor turns is not told back to it | knobs_quiet | knob_put |
| rec_ | 813a1da0 | 1,356 | engine/editor.c:39 | `static record_t rec_;` |  | patch_from, record, stored |  |
| cut_ | 813a22ec | 4 | engine/actions.c:55 | `static uint32_t cut_;` | what was switched off for want of time, until the screen that says so is left | act_run, over_seen | over_cut |
| t.40 | 813a22f0 | 1,520 | engine/actions.c:89 or engine/bootarea.c:19 or engine/state.c:166 | static in act_register() or crc32() or old_layout() | see its contract | |  |
| common | 813a28e0 | 2,048 | engine/panel.c:10 | `static ev_t ev_[EVENTS]; static volatile uint32_t ev_in, ev_out; static bind_t local[128], common[256]; static` |  |  | common_binds, ui_poll |
| ncommon | 813a30e0 | 4 | engine/panel.c:10 | `static ev_t ev_[EVENTS]; static volatile uint32_t ev_in, ev_out; static bind_t local[128], common[256]; static` |  | common_binds | ui_poll |
| layer | 813a30e4 | 4 | inside a function | a constant of its own | | |  |
| where | 813a30e8 | 100 | engine/store.c:26 | `static uint8_t where[GROUPS], turn[GROUPS], spare[BLOCKS]; static int next_block; static uint8_t page_[SECTOR]` | where[group]: its block, 0 none | log_erase, log_open, log_write, speed_run | draw_save, log_read, name_start, save_event |
| sc_rec | 813a314c | 1,356 | engine/scenes.c:67 | `static record_t sc_rec;` |  | scenes_read |  |
| b.60 | 813a3698 | 256 | engine/editor.c:130 or engine/store.c:19 or engine/wire.c:35 | static in record() or flash_is() or editor_poll() | see its contract | |  |
| sh | 813a3798 | 104 | engine/store.c:63 | `static struct` |  | e_tuner, enter_, entry, shelf_drop, shelf_open, shelf_put, window |  |
| t.52 | 813a3800 | 976 | engine/actions.c:89 or engine/bootarea.c:19 or engine/state.c:166 | static in act_register() or crc32() or old_layout() | see its contract | |  |
| boot_free | 813a3bd0 | 1 | engine/bootarea.c:17 | `static uint8_t boot_free; static uint32_t why_, guard_` | 1: the guard is down, flash_erase() and flash_write() may go there; the chip's bits as last seen; a checked boot loader waits for the user's key, and its sum | boot_write | flash_erase, flash_write |
| spare | 813a3bd4 | 128 | engine/store.c:26 | `static uint8_t where[GROUPS], turn[GROUPS], spare[BLOCKS]; static int next_block; static uint8_t page_[SECTOR]` | where[group]: its block, 0 none | give_up, log_erase, log_open, log_write |  |
| next_block | 813a3c54 | 4 | engine/store.c:26 | `static uint8_t where[GROUPS], turn[GROUPS], spare[BLOCKS]; static int next_block; static uint8_t page_[SECTOR]` | where[group]: its block, 0 none | log_open, log_write |  |
| turn | 813a3c58 | 100 | engine/drums.c:9 | `static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; st` | pos: steps since the start of the bar | boot_entry, boot_sector, boot_write, equalise, hit, log_open, log_write | edit_event |
| r.45 | 813a3cbc | 1,356 | engine/scenes.c:71 | static in patch_put() | see its contract | |  |
| why_ | 813a4208 | 4 | engine/bootarea.c:17 | `static uint8_t boot_free; static uint32_t why_, guard_` | 1: the guard is down, flash_erase() and flash_write() may go there; the chip's bits as last seen; a checked boot loader waits for the user's key, and its sum | boot_why | health_look |
| boot_waits | 813a420c | 4 | engine/bootarea.c:17 | `static uint8_t boot_free; static uint32_t why_, guard_` | 1: the guard is down, flash_erase() and flash_write() may go there; the chip's bits as last seen; a checked boot loader waits for the user's key, and its sum | boot_offer, record | boot_go, health_look |
| scr | 813a4210 | 384 | inside a function | a constant of its own | | |  |
| local | 813a4390 | 1,024 | engine/panel.c:10 | `static ev_t ev_[EVENTS]; static volatile uint32_t ev_in, ev_out; static bind_t local[128], common[256]; static` |  |  | screen_binds, ui_poll |
| nlocal | 813a4790 | 4 | engine/panel.c:10 | `static ev_t ev_[EVENTS]; static volatile uint32_t ev_in, ev_out; static bind_t local[128], common[256]; static` |  | screen_binds, screen_first, screen_go | ui_poll |
| before | 813a4794 | 1 | inside a function | a constant of its own | | |  |
| ev_in | 813a4798 | 4 | engine/panel.c:10 | `static ev_t ev_[EVENTS]; static volatile uint32_t ev_in, ev_out; static bind_t local[128], common[256]; static` |  | ui_post | ui_poll |
| ev_out | 813a479c | 4 | engine/panel.c:10 | `static ev_t ev_[EVENTS]; static volatile uint32_t ev_in, ev_out; static bind_t local[128], common[256]; static` |  | ui_poll | ui_post |
| ev_ | 813a47a0 | 512 | engine/panel.c:10 | `static ev_t ev_[EVENTS]; static volatile uint32_t ev_in, ev_out; static bind_t local[128], common[256]; static` |  | ui_post | ui_poll |
| boot_crc | 813a49a0 | 4 | engine/bootarea.c:17 | `static uint8_t boot_free; static uint32_t why_, guard_` | 1: the guard is down, flash_erase() and flash_write() may go there; the chip's bits as last seen; a checked boot loader waits for the user's key, and its sum | boot_offer | boot_go |
| lost.29 | 813a49a4 | 1 | engine/bootarea.c:99 | static in boot_go() | see its contract | |  |
| at.51 | 813a49a8 | 4 | engine/actions.c:50 or engine/actions.c:57 or engine/frame.c:47 | static in act_event() or act_run() or equalise() | see its contract | |  |
| wait.50 | 813a49ac | 4 | engine/state.c:196 | static in settings_poll() | see its contract | |  |
| cable_on | 813a49b0 | 1 | engine/bootarea.c:85 | `extern volatile uint32_t e_in_top; static uint8_t cable_on; static int cable_sent, cable_back; static uint32_t` |  | health_midi | health_step, looped |
| cable_back | 813a49b4 | 4 | engine/bootarea.c:85 | `extern volatile uint32_t e_in_top; static uint8_t cable_on; static int cable_sent, cable_back; static uint32_t` |  | health_midi, looped | health_step |
| cable_sent | 813a49b8 | 4 | engine/bootarea.c:85 | `extern volatile uint32_t e_in_top; static uint8_t cable_on; static int cable_sent, cable_back; static uint32_t` |  | health_midi, health_step | looped |
| cable_at | 813a49bc | 4 | engine/bootarea.c:85 | `extern volatile uint32_t e_in_top; static uint8_t cable_on; static int cable_sent, cable_back; static uint32_t` |  | health_midi, health_step |  |
| shown_at | 813a49c0 | 4 | engine/panel.c:10 | `static ev_t ev_[EVENTS]; static volatile uint32_t ev_in, ev_out; static bind_t local[128], common[256]; static` |  | panel_start, ui_poll |  |
| lamp | 813a49c4 | 152 | engine/panel.c:64 | `static struct` |  | lamps_step, led |  |
| restless | 813a4a5c | 11 | engine/drv.c:102 | `static uint32_t mean_[11]; static uint8_t restless[11];` |  | v_adc_init, v_adc_moved |  |
| mean_ | 813a4a68 | 44 | engine/drv.c:102 | `static uint32_t mean_[11]; static uint8_t restless[11];` |  | v_adc_init, v_adc_moved |  |
| tick_ | 813a4a94 | 2 | engine/panel.c:31 | `static struct` | with, other: number + 1 | panel_scan |  |
| quiet_ | 813a4a96 | 2 | engine/panel.c:31 | `static struct` | with, other: number + 1 | panel_scan, said |  |
| enc_ | 813a4a98 | 16 | engine/panel.c:56 | `static const uint32_t ENC_AT[4]` | ---- the four knobs: a chip's counters, four steps to a click ---- | turned_by |  |
| key_ | 813a4aa8 | 128 | engine/panel.c:31 | `static struct` | with, other: number + 1 | key_step, panel_start |  |
| pit_ | 813a4b28 | 4 | inside a function | a constant of its own | | |  |
| gpt_ | 813a4b2c | 4 | inside a function | a constant of its own | | |  |
| in_new | 813a4b30 | 1 | inside a function | a constant of its own | | |  |
| out_got | 813a4b34 | 4 | inside a function | a constant of its own | | |  |
| out_put | 813a4b38 | 4 | inside a function | a constant of its own | | |  |
| in_got | 813a4b3c | 4 | inside a function | a constant of its own | | |  |
| in_put | 813a4b40 | 4 | inside a function | a constant of its own | | |  |
| din_in | 813a4b44 | 256 | inside a function | a constant of its own | | |  |
| din_out | 813a4c44 | 256 | inside a function | a constant of its own | | |  |
| left.19 | 813a4d44 | 4 | engine/panel.c:80 | static in clock_tick() | see its contract | |  |
| q_in | 813a4d48 | 4 | engine/wire.c:9 | `static uint8_t q_[QUEUE]; static uint32_t q_in, q_out; static int sent_;` | a message: kind, length (2), data | editor_tell | editor_push |
| q_out | 813a4d4c | 4 | engine/wire.c:9 | `static uint8_t q_[QUEUE]; static uint32_t q_in, q_out; static int sent_;` | a message: kind, length (2), data | editor_push | editor_tell |
| sent_ | 813a4d50 | 4 | engine/wire.c:9 | `static uint8_t q_[QUEUE]; static uint32_t q_in, q_out; static int sent_;` | a message: kind, length (2), data | editor_push |  |
| last.58 | 813a4d54 | 4 | engine/state.c:87 | static in tap() | see its contract | |  |
| n.57 | 813a4d58 | 4 | engine/drv.c:69 or engine/state.c:87 or ui/more.c:11 | static in v_pins() or tap() or foot_name() | see its contract | |  |
| gap.56 | 813a4d60 | 8 | engine/state.c:87 | static in tap() | see its contract | |  |
| t.49 | 813a4d68 | 976 | engine/actions.c:89 or engine/bootarea.c:19 or engine/state.c:166 | static in act_register() or crc32() or old_layout() | see its contract | |  |
| bank_no.42 | 813a5138 | 1 | engine/actions.c:80 | static in midi_rest() | see its contract | |  |
| high.41 | 813a5139 | 1 | engine/actions.c:80 | static in midi_rest() | see its contract | |  |
| at.38 | 813a513c | 4 | engine/actions.c:50 or engine/actions.c:57 or engine/frame.c:47 | static in act_event() or act_run() or equalise() | see its contract | |  |
| over.37 | 813a5140 | 4 | engine/actions.c:57 | static in act_run() | see its contract | |  |
| lit.35 | 813a5144 | 11 | engine/actions.c:57 | static in act_run() | see its contract | |  |
| was.34 | 813a5150 | 32 | engine/actions.c:57 or ui/ui.c:237 or ui/ui.c:280 | static in act_run() or cpu_max_step() or draw_home() | see its contract | |  |
| state.33 | 813a5170 | 32 | engine/actions.c:57 | static in act_run() | see its contract | |  |
| moved.46 | 813a5190 | 166 | engine/scenes.c:41 | static in scene_set() | see its contract | |  |
| to.44 | 813a5238 | 12 | inside a function | a constant of its own | | |  |
| b.21 | 813a5244 | 380 | engine/editor.c:130 or engine/store.c:19 or engine/wire.c:35 | static in record() or flash_is() or editor_poll() | see its contract | |  |
| s.22 | 813a53c0 | 512 | engine/wire.c:35 or ui/more.c:69 or ui/ui.c:100 | static in editor_poll() or setup_turn() or cpu() | see its contract | |  |
| at.27 | 813a55c0 | 4 | engine/actions.c:50 or engine/actions.c:57 or engine/frame.c:47 | static in act_event() or act_run() or equalise() | see its contract | |  |
| have.26 | 813a55c4 | 4 | engine/wire.c:35 | static in editor_poll() | see its contract | |  |
| b.25 | 813a55c8 | 512 | engine/editor.c:130 or engine/store.c:19 or engine/wire.c:35 | static in record() or flash_is() or editor_poll() | see its contract | |  |
| len.23 | 813a57c8 | 4 | engine/midi.c:72 or engine/wire.c:35 | static in e_midi() or editor_poll() | see its contract | |  |
| want_ | 813a57cc | 4 | engine/wire.c:28 | `static uint8_t in_[IN_MAX + 64] __attribute__((aligned(4))); static int want_, got_;` | the message being put together | frame |  |
| got_ | 813a57d0 | 4 | engine/wire.c:28 | `static uint8_t in_[IN_MAX + 64] __attribute__((aligned(4))); static int want_, got_;` | the message being put together | frame |  |
| told.0 | 813a57d4 | 1 | engine/bootarea.c:40 or ui/ui.c:301 | static in boot_up() or tick() | see its contract | |  |
| in_ | 813a57d8 | 8,512 | engine/wire.c:28 | `static uint8_t in_[IN_MAX + 64] __attribute__((aligned(4))); static int want_, got_;` | the message being put together | frame | editor_poll |
| q_ | 813a7918 | 32,768 | engine/wire.c:9 | `static uint8_t q_[QUEUE]; static uint32_t q_in, q_out; static int sent_;` | a message: kind, length (2), data | editor_tell | at_ |
| NOTHING | 813af918 | 8,192 | engine/store.c:92 | `static uint32_t NOTHING[0x800];` | what an empty place sounds like |  | cab_data, cap_data |
| page_ | 813b1918 | 4,096 | engine/store.c:26 | `static uint8_t where[GROUPS], turn[GROUPS], spare[BLOCKS]; static int next_block; static uint8_t page_[SECTOR]` | where[group]: its block, 0 none |  | enter_, log_write |
