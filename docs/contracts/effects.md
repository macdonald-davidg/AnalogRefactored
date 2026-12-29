# Contracts: effects

**needs**: the caller's duty. **gives**: what holds afterwards, and the value. **touches**: all it changes. **fails**: what it does when something goes wrong. The lines below them come from the source by themselves.

## effects/blend_drive/blend_drive.c

### popt

`INL void popt(float v, float lo, float hi, float scale, float *out)`  (line 65)

- **needs**: v a mod knob
- **gives**: at 0 the version's part stays, else the knob's value, held in its range
- **touches**: the number at out
- **fails**: never
- calls: clampf

### pick

`static int pick(float v, int hi, float dflt)`  (line 71)

- **needs**: nothing
- **gives**: which entry a switch knob names; at 0 the version's own
- **touches**: nothing
- **fails**: held within the list
- calls: clampf

### log2_up

`static float log2_up(float x)`  (line 77)

- **needs**: x above 0
- **gives**: an upper bound of log2(x), at most 1 too large
- **touches**: nothing
- **fails**: never for x above 0
- calls: nothing of ours

### pot

`INL float pot(float r)`  (line 85)

- **needs**: r in kOhm, 0 or more
- **gives**: the conductance of that part of the pot, wiper included
- **touches**: nothing
- **fails**: never infinite
- calls: nothing of ours

### design

`static void design(const float *p, int full)`  (line 87)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: clampf, log2_up, pick, popt, pot

### set_level

`static void set_level(const float *p)`  (line 196)

- **needs**: p the live knobs
- **gives**: the output pot with the load behind it
- **touches**: S.lev
- **fails**: held at the pot's ends
- calls: taper_log

### restart

`static void restart(const float *params)`  (line 202)

- **needs**: params the live knobs
- **gives**: see the function
- **touches**: S
- **fails**: never
- calls: design, set_level

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 214)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: see the function
- **touches**: all of its state
- **fails**: never
- calls: restart

### run_gain

`static __attribute__((noinline)) void run_gain(float *restrict x, float *restrict mix, float *restrict cl, int n)`  (line 221)

- **needs**: n samples
- **gives**: the gain stage: op-amp with its speed and its limits
- **touches**: x, the loop's states in S
- **fails**: never
- calls: clampf, ftanh

### clip_loop

`static inline __attribute__((always_inline)) void clip_loop(const float *restrict x, float *restrict mix, const float *restrict cl, int n, const int nd)`  (line 278)

- **needs**: nd how many diodes are fitted
- **gives**: the clipping stage solved for each sample
- **touches**: x, the loop's states in S
- **fails**: Newton stops at MAXIT with the best there is
- calls: clampf, fexp2

### run_clip

`static __attribute__((noinline)) void run_clip(int n)`  (line 332)

- **needs**: n samples
- **gives**: clip_loop() for the diodes fitted
- **touches**: x, S
- **fails**: as clip_loop()
- calls: clip_loop

### run_tone

`static __attribute__((noinline)) void run_tone(const float *restrict mix, float *restrict x, int n, float lev)`  (line 343)

- **needs**: n samples; lev the level at the block's start
- **gives**: tone stage and output, the level gliding
- **touches**: x, the loop's states in S
- **fails**: never
- calls: nothing of ours

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 376)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; works for any n up to 64
- calls: clampf, design, down2, dsp_bits, restart, run_clip, run_gain, run_tone, set_level, up2

## effects/brit_fuzz/brit_fuzz.c

### popt

`INL void popt(float v, float lo, float hi, float scale, float *out)`  (line 86)

- **needs**: v a mod knob
- **gives**: at 0 the version's part stays, else the knob's value, held in its range
- **touches**: the number at out
- **fails**: never
- calls: clampf

### pot

`INL float pot(float r)`  (line 92)

- **needs**: r in kOhm, 0 or more
- **gives**: r, never below the wiper's own resistance
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### inv0

`INL float inv0(float r)`  (line 93)

- **needs**: r 0 or more
- **gives**: 1 / r, 0 for a part that is not there
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### flog2

`INL float flog2(float x)`  (line 95)

- **needs**: x above 0
- **gives**: log2(x) within 0.01
- **touches**: nothing
- **fails**: wrong for 0 or less: not asked
- calls: dsp_bits, dsp_float

### maxf

`INL float maxf(float a, float b)`  (line 102)

- **needs**: nothing
- **gives**: the larger of the two, in one instruction
- **touches**: nothing
- **fails**: not a number loses
- calls: nothing of ours

### minf

`INL float minf(float a, float b)`  (line 112)

- **needs**: nothing
- **gives**: the smaller of the two, in one instruction
- **touches**: nothing
- **fails**: not a number loses
- calls: nothing of ours

### ex

`INL float ex(float a)`  (line 122)

- **needs**: nothing
- **gives**: 2 to the a
- **touches**: nothing
- **fails**: held from below at 2 to the -120
- calls: fexp2, maxf

### far_off

`static __attribute__((noinline)) float far_off(float u, float w, float a, float d)`  (line 126)

- **needs**: a step of Newton that goes far
- **gives**: a step in the logarithm instead, so the exponential cannot run away
- **touches**: nothing
- **fails**: never
- calls: flog2, maxf

### limit

`INL float limit(float u, float w, float a, float top)`  (line 135)

- **needs**: u the old, w the new voltage of a junction
- **gives**: w, held where the step was too far, not above top
- **touches**: nothing
- **fails**: never
- calls: far_off, minf

### still

`INL int still(float d, float x, float w, float la, const float tol)`  (line 144)

- **needs**: a junction's step and place
- **gives**: 1 when it has settled or conducts nothing
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### next

`INL void next(int i, float w, const int line)`  (line 152)

- **needs**: i one of the junctions
- **gives**: a first guess for the next sample, on a line through the last two when line is 1
- **touches**: S.u[i], S.w[i]
- **fails**: never
- calls: maxf

### tran

`INL tl tran(const int i, float u, float w, const bjt q, const float *la, const float *ib0, const float *ic0)`  (line 160)

- **needs**: i the transistor, u and w its two junctions
- **gives**: its currents and their slopes there
- **touches**: nothing
- **fails**: never
- calls: ex

### solve

`INL int solve(const lin *l, const float *restrict j, float x1, float x2, const float *restrict ib0, const float *restrict ic0, float id0, float *restrict v, const int k3, const int maxit)`  (line 177)

- **needs**: l the circuit's linear part, j its currents; S.u the first guess
- **gives**: the transistors' junctions balance with the circuit; how many steps it took
- **touches**: S.u, v
- **fails**: stops at maxit steps with the best there is; run() then deals with it
- calls: ex, far_off, limit, maxf, minf, next, still, tran

### transistor

`static void transistor(bjt *q, float h, float leak)`  (line 304)

- **needs**: h the gain, leak in mA
- **gives**: the transistor's numbers
- **touches**: q
- **fails**: a leak below its least is held there
- calls: nothing of ours

### bias_point

`static __attribute__((noinline)) void bias_point(const float *r, float vcc, float ga)`  (line 313)

- **needs**: the parts of the circuit
- **gives**: the voltages at rest, found by many small steps of the supply
- **touches**: S.u, S.ib0, S.ic0, S.w
- **fails**: never for the parts' ranges
- calls: ex, inv0, solve

### clear

`static void clear(void)`  (line 367)

- **needs**: nothing
- **gives**: the filters between the two rates are silent
- **touches**: S.up, S.dn
- **fails**: never
- calls: nothing of ours

### stamp

`static void stamp(float a[4][7], int i, int k, float g)`  (line 374)

- **needs**: i, k two nodes
- **gives**: a conductance between them in the matrix
- **touches**: a
- **fails**: never
- calls: nothing of ours

### network

`static __attribute__((noinline)) void network(const float *r, float tone, float vol, float gt, float go)`  (line 384)

- **needs**: the parts, tone and volume
- **gives**: the passive part behind the transistors, solved
- **touches**: S.l and the numbers of the tone part
- **fails**: never for real parts
- calls: inv0, pot, stamp

### design

`static void design(const float *p, int full)`  (line 435)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: bias_point, clampf, clear, inv0, network, popt, pot, taper_log, transistor

### restart

`static void restart(const float *params)`  (line 506)

- **needs**: params the live knobs
- **gives**: see the function
- **touches**: S
- **fails**: never
- calls: clear, design

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 514)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: see the function
- **touches**: all of its state
- **fails**: never
- calls: restart

### run

`INL void run(float *restrict x, int n, const int k3)`  (line 524)

- **needs**: n samples at the higher rate, volts
- **gives**: the circuit's output for them
- **touches**: x, the loop's states in S
- **fails**: a sample that does not settle is tried again from rest, then the last value stands
- calls: solve

### run_one

`static __attribute__((noinline)) void run_one(float *restrict x, int n)`  (line 579)

- **needs**: as run()
- **gives**: run() for the MkI
- **touches**: x, S
- **fails**: as run()
- calls: run

### run_three

`static __attribute__((noinline)) void run_three(float *restrict x, int n)`  (line 580)

- **needs**: as run()
- **gives**: run() for the version with three stages
- **touches**: x, S
- **fails**: as run()
- calls: run

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 582)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; works for any n up to 64
- calls: clampf, design, down2, dsp_bits, restart, run_one, run_three, up2

## effects/dyn/dyn.c

### clampf

`static float clampf(float x, float lo, float hi)`  (line 53)

- **needs**: lo not above hi
- **gives**: x held within lo and hi
- **touches**: nothing
- **fails**: not a number gives lo
- calls: nothing of ours

### clear_state

`static void clear_state(void)`  (line 60)

- **needs**: nothing
- **gives**: the filters are silent
- **touches**: S.z (Dyn EQ: also the follower)
- **fails**: never
- calls: nothing of ours

### coef_ms

`static float coef_ms(float ms)`  (line 69)

- **needs**: ms above 0
- **gives**: a one pole filter's step for that time
- **touches**: nothing
- **fails**: never
- calls: dsp_exp2

### bandpass

`static void bandpass(dsp_biquad *k, float f0, float q)`  (line 75)

- **needs**: f0 below half the rate, q above 0
- **gives**: the band's filter
- **touches**: k
- **fails**: never
- calls: dsp_sincos

### design_main

`static void design_main(void)`  (line 88)

- **needs**: S.p, S.gdb
- **gives**: the filter in the sound's way for the gain of now
- **touches**: S.k[0]
- **fails**: never
- calls: clampf, dsp_peaking_cq

### update

`static int update(const float *params, int full)`  (line 94)

- **needs**: full 1: all
- **gives**: what hangs on knobs that moved; 1 when the band moved
- **touches**: S.p, S.sc, the follower's steps
- **fails**: every knob is held within its range
- calls: bandpass, clampf, coef_ms, dsp_bits

### gain_db

`static float gain_db(float env)`  (line 111)

- **needs**: env the follower
- **gives**: by how many dB the band moves now
- **touches**: nothing
- **fails**: 0 below the threshold, never beyond Range
- calls: clampf, dsp_log2

### level_of

`static float level_of(const float *params)`  (line 123)

- **needs**: params the live knobs
- **gives**: the Level knob as a factor
- **touches**: nothing
- **fails**: held within +-15 dB
- calls: clampf, dsp_exp2

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 128)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: the dynamic band from rest, at these knobs without a glide
- **touches**: all of its state
- **fails**: never
- calls: clear_state, design_main, level_of, update

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 138)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the dynamic band; the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; n as given
- calls: clear_state, design_main, dsp_bits, dsp_tdf2_run, gain_db, level_of, update

## effects/filter_dist/filter_dist.c

### popt

`INL int popt(float v, float lo, float hi, float scale, float *out)`  (line 57)

- **needs**: v a mod knob
- **gives**: 1 and the knob's value held in its range; 0: the version's part stays
- **touches**: the number at out
- **fails**: never
- calls: clampf

### pick

`static int pick(float v, int hi, float dflt)`  (line 65)

- **needs**: nothing
- **gives**: which entry a switch knob names; at 0 the version's own
- **touches**: nothing
- **fails**: held within the list
- calls: clampf

### jfet

`INL float jfet(float b, float g, float i2b, float c)`  (line 72)

- **needs**: the stage's numbers from design()
- **gives**: the FET's current, without a loop
- **touches**: nothing
- **fails**: 0 when cut off
- calls: fsqrt

### design

`static void design(const float *p, int full)`  (line 77)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: clampf, jfet, pick, popt, taper_log

### set_volume

`static void set_volume(const float *p)`  (line 166)

- **needs**: p the live knobs
- **gives**: the volume pot as a factor
- **touches**: S.vol
- **fails**: held at the pot's ends
- calls: taper_log

### restart

`static void restart(const float *params)`  (line 168)

- **needs**: params the live knobs
- **gives**: see the function
- **touches**: S
- **fails**: never
- calls: design, set_volume

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 180)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: see the function
- **touches**: all of its state
- **fails**: never
- calls: restart

### run_opamp

`static __attribute__((noinline)) void run_opamp(float *x, int n)`  (line 187)

- **needs**: n samples
- **gives**: the gain stage: op-amp with its speed and its limits
- **touches**: x, the loop's states in S
- **fails**: never
- calls: ftanh

### clip_loop

`static inline __attribute__((always_inline)) void clip_loop(float *x, int n, const int nd)`  (line 235)

- **needs**: nd how many diodes are fitted
- **gives**: the clipping stage solved for each sample
- **touches**: x, the loop's states in S
- **fails**: Newton stops at MAXIT with the best there is
- calls: clampf, fexp2

### run_clip

`static __attribute__((noinline)) void run_clip(float *x, int n)`  (line 281)

- **needs**: n samples
- **gives**: clip_loop() for the diodes fitted
- **touches**: x, S
- **fails**: as clip_loop()
- calls: clip_loop

### run_jfet

`static __attribute__((noinline)) void run_jfet(float *x, int n)`  (line 292)

- **needs**: n samples
- **gives**: the output transistor
- **touches**: x, its capacitors
- **fails**: never: solved without a loop
- calls: fsqrt

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 312)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; works for any n up to 64
- calls: clampf, design, down2, dsp_bits, restart, run_clip, run_jfet, run_opamp, set_volume, up2

## effects/fx/acoustic.c

### wipe

`static void wipe(void)`  (line 14)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### branch

`static void branch(float *q, float a, float b, float f, float l, float c, float r)`  (line 17)

- **needs**: parts in kOhm, uF; c, r above 0
- **gives**: the pot's branch as a one pole filter: gain and pole at q
- **touches**: the two numbers at q
- **fails**: never
- calls: dsp_sincos

### aim

`static void aim(const float *p, float q[3][2])`  (line 25)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: branch, clampf

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 32)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: see the function
- **touches**: all of its memory
- **fails**: never
- calls: aim, k01, wipe

### chain

`static __attribute__((noinline)) void chain(const bq_t *k, int m, float *z, float *x)`  (line 40)

- **needs**: m filters at k with their memories at z
- **gives**: the block of 64 went through them one after the other, in place
- **touches**: x, the memories at z
- **fails**: never
- calls: bq_block

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 46)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, chain, clampf, ctl, k01, sane, wipe, zero

## effects/fx/acpre.c

### aim

`static void aim(const float *p, float *q)`  (line 19)

- **needs**: p the live knobs, q room for the levels
- **gives**: the levels and shares the preamplifier glides to
- **touches**: q
- **fails**: knobs beyond their range are cut to it
- calls: clampf, db2lin, k01

### wood

`static void wood(int s)`  (line 20)

- **needs**: s 0 to 2
- **gives**: the seven resonances of that guitar
- **touches**: S.r, S.share
- **fails**: never
- calls: bq_band

### design

`static void design(const float *p, int all)`  (line 21)

- **needs**: p the live knobs
- **gives**: the filters behind Bass, Treble, Notch and Low Cut a share of the way nearer to their knobs; all: at them
- **touches**: S.k, S.at
- **fails**: knobs beyond their range are cut to it
- calls: bq_high, bq_peak, clampf

### wipe

`static void wipe(void)`  (line 38)

- **needs**: nothing
- **gives**: the preamplifier silent, its levels kept
- **touches**: its lines and filters
- **fails**: never
- calls: zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 39)

- **needs**: the main loop, the sound faded out; params the block's knobs, word: the length of a beat in ms
- **gives**: the preamplifier from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, bq_peak, clampf, design, wipe, wood

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 48)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs, key the clean guitar; ctl() before
- **gives**: the block played through the preamplifier; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and rests
- calls: aim, bq_block, bq_two, clampf, ctl, db2lin, design, hz_pole, k01, lin2db, sane, wipe, wood, zero

## effects/fx/amp.c

### a2_quick

`static float *a2_quick(void)`  (line 42)

- **needs**: nothing
- **gives**: the place of the fast memory an A2 network may use
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### look

`INL float look(float u, const float (*t)[2])`  (line 58)

- **needs**: u the sum a gate got, in steps of 1/32; t a table of tables()
- **gives**: the gate's curve there, straight between two steps
- **touches**: nothing
- **fails**: held at the ends of the table
- calls: nothing of ours

### rows12

`static __attribute__((noinline)) void rows12(const float *restrict b, const float *restrict w, const float *restrict h, float x, float *restrict a, const float (*const *tb)[2], const float *e)`  (line 68)

- **needs**: 12 units; tables(), the network's numbers at b, w
- **gives**: the gates of a layer, each through its curve, in assembly
- **touches**: the numbers at a
- **fails**: never
- calls: nothing of ours

### rows16

`static __attribute__((noinline)) void rows16(const float *restrict b, const float *restrict w, const float *restrict h, float x, float *restrict a, const float (*const *tb)[2], const float *e)`  (line 86)

- **needs**: 16 units; as rows12()
- **gives**: the same for 16 units
- **touches**: the numbers at a
- **fails**: never
- calls: nothing of ours

### rows

`INL void rows(int H, const float *b, const float *w, const float *h, float x, float *a, const float (*const *tb)[2], const float *e)`  (line 100)

- **needs**: H 12 or 16; as rows12()
- **gives**: the gates of a layer
- **touches**: the numbers at a
- **fails**: never
- calls: rows12, rows16

### rows#2

`static void rows(int H, const float *restrict b, const float *restrict w, const float *restrict h, float x, float *restrict a, const float (*const *tb)[2], const float *e)`  (line 111)

- **needs**: the PC's version in plain C
- **gives**: the same numbers, for the checks
- **touches**: the numbers at a
- **fails**: never
- calls: look

### own

`INL void own(int H, const float *restrict b, const float *restrict d, const float *restrict h, float x, float *restrict a, const float (*t)[2])`  (line 123)

- **needs**: a layer whose units hear only themselves; H a multiple of 4
- **gives**: its gates
- **touches**: the numbers at a
- **fails**: never
- calls: look

### cells

`INL float cells(int H, const float *restrict a, float *restrict c, float *restrict h, const float *restrict o, float s, const float (*t)[2])`  (line 140)

- **needs**: the gates at a, H a multiple of 4
- **gives**: the units' memories and outputs one sample on; s with the layer's share of the sound added
- **touches**: c, h
- **fails**: never
- calls: look

### bias

`static void bias(void)`  (line 166)

- **needs**: S.voice, S.set
- **gives**: Gain and Master as a shift of each gate, so that they cost nothing in each sample
- **touches**: bx
- **fails**: never
- calls: NET

### tables

`static __attribute__((noinline)) void tables(void)`  (line 174)

- **needs**: nothing
- **gives**: the curves of the gates in 512 steps
- **touches**: th, tg, sg
- **fails**: never
- calls: dsp_exp2

### voice

`static void voice(int v)`  (line 183)

- **needs**: v below the number of voices
- **gives**: voice v plays from rest, faded in
- **touches**: S, ST, the network's working copies
- **fails**: a capture that is none of ours plays the guitar dry (capture.h)
- calls: A2OF, NET, a2_bind, bias, tables, zero

### aim

`static void aim(const float *p, float *q)`  (line 225)

- **needs**: p the live knobs, a voice is loaded
- **gives**: what the block needs of them: q[0] the input, Input and what Gain adds or takes in front of the network, q[1] Volume with the loudness Gain has changed taken back
- **touches**: the numbers at q
- **fails**: every knob is held within its range; a capture below a Gain of 25 goes on along the last measured line of its loudness
- calls: NET, clampf, db2lin, k01

### eq

`static void eq(const float *p, int all)`  (line 239)

- **needs**: p the live knobs; all 1: jump, 0: glide
- **gives**: the tone controls stand or move towards the knobs
- **touches**: the five filters, S.eq
- **fails**: never
- calls: bq_peak, clampf

### voice_of

`static int voice_of(const float *p)`  (line 251)

- **needs**: nothing
- **gives**: the voice the knob chooses, from 0
- **touches**: nothing
- **fails**: held within the voices there are
- calls: clampf

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 252)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the learned amplifiers (and, with CAPTURE, the capture player Open NAM) from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: a2_start, aim, eq, fetch, k01, voice, voice_of, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 267)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the learned amplifiers (and, with CAPTURE, the capture player Open NAM); knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: A2OF, NET, a2_quiet, a2_run, aim, bias, bq_block, cells, clampf, ctl, dot4, eq, k01, own, rows, sane, voice, voice_of, zero

## effects/fx/autowah.c

### aim

`static void aim(const float *p, float *q)`  (line 10)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 15)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the moving filter from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 23)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, key the guitar before the chain, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the moving filter; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, db2lin, dsp_exp2, dsp_sincos, ftanh, noise, rate_hz, sane, sec_pole, turns, wave

## effects/fx/barber.c

### wipe

`static void wipe(void)`  (line 14)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### aim

`static void aim(const float *p, float *q)`  (line 21)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 26)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the endless sweeps from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, clampf, wipe, zero

### place

`INL float place(int k, int side, float st, int n)`  (line 35)

- **needs**: k below n
- **gives**: where voice k is on its way, 0 to 1
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### hill

`INL float hill(float x)`  (line 36)

- **needs**: x 0 to 1
- **gives**: 0 at both ends, 1 in the middle, smooth
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 38)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the endless sweeps; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, dsp_exp2, dsp_sincos, fsqrt, hill, k01, place, rate_hz, sane, tap, turns, wipe

## effects/fx/bass.c

### aim

`static void aim(const float *p, float *q)`  (line 25)

- **needs**: p the live knobs, q room for the levels
- **gives**: the levels and shares the bass effect glides to
- **touches**: q
- **fails**: knobs beyond their range are cut to it
- calls: clampf, db2lin, dsp_exp2, k01

### glide

`static __attribute__((unused)) void glide(const float *p, int all)`  (line 37)

- **needs**: p the live knobs
- **gives**: the filters a share of the way nearer to their knobs; all: at them
- **touches**: S.k, S.at
- **fails**: knobs beyond their range are cut to it
- calls: bq_high, bq_low, bq_peak, clampf, dsp_exp2

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 74)

- **needs**: the main loop, the sound faded out; params the block's knobs, word: the length of a beat in ms
- **gives**: the bass effect from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, clampf, glide, zero

### bend

`INL float bend(float v)`  (line 89)

- **needs**: any number
- **gives**: v pressed softly into -1 to 1
- **touches**: nothing
- **fails**: never
- calls: fsqrt

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 91)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs; ctl() before
- **gives**: the block played through the bass effect; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and rests
- calls: aim, bend, bq_block, bq_two, clampf, ctl, db2lin, down2, ftanh, glide, hz_pole, k01, lin2db, sane, sec_pole, up2

## effects/fx/basseq.c

### design

`static void design(void)`  (line 23)

- **needs**: S.at holds knobs within their range
- **gives**: the filters for them; S.on: which of them do something
- **touches**: S.k, S.on
- **fails**: never
- calls: bq_high, bq_low, bq_peak, dsp_exp2, dsp_shelf

### aim

`static void aim(const float *p, float *q)`  (line 54)

- **needs**: p the live knobs, q room for the levels
- **gives**: the levels and shares the equalizer glides to
- **touches**: q
- **fails**: knobs beyond their range are cut to it
- calls: clampf, db2lin, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 65)

- **needs**: the main loop, the sound faded out; params the block's knobs, word: the length of a beat in ms
- **gives**: the equalizer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, design, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 79)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs, key the clean guitar; ctl() before
- **gives**: the block played through the equalizer; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and rests
- calls: aim, bq_block, bq_two, clampf, ctl, design, sane, zero

## effects/fx/bassmod.c

### tri

`INL float tri(uint32_t ph)`  (line 23)

- **needs**: ph the place in the wave, 2 to the 32 a turn
- **gives**: a triangle from -1 to 1
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### aim

`static void aim(const float *p, int mode, float *q)`  (line 25)

- **needs**: p the live knobs, q room for the levels
- **gives**: the levels and shares the effect glides to
- **touches**: q
- **fails**: knobs beyond their range are cut to it
- calls: clampf, k01

### wipe

`static void wipe(void)`  (line 40)

- **needs**: nothing
- **gives**: the effect silent, its levels kept
- **touches**: its lines and filters
- **fails**: never
- calls: zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 41)

- **needs**: the main loop, the sound faded out; params the block's knobs, word: the length of a beat in ms
- **gives**: the effect from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, clampf, wipe

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 49)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs, key the clean guitar; ctl() before
- **gives**: the block played through the effect; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and rests
- calls: aim, bq_block, bq_low, clampf, ctl, dsp_exp2, ftanh, hz_pole, k01, rate_hz, sane, tap, taps, tri, turns, wave, wipe

## effects/fx/bfilter.c

### aim

`static void aim(const float *p, float *q)`  (line 11)

- **needs**: p the live knobs, q room for the levels
- **gives**: the levels and shares the filter glides to
- **touches**: q
- **fails**: knobs beyond their range are cut to it
- calls: clampf, dsp_exp2, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 15)

- **needs**: the main loop, the sound faded out; params the block's knobs, word: the length of a beat in ms
- **gives**: the filter from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 22)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs, key the clean guitar; ctl() before
- **gives**: the block played through the filter; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and rests
- calls: aim, clampf, ctl, db2lin, dsp_exp2, dsp_sincos, fsqrt, ftanh, hz_pole, sane, sec_pole

## effects/fx/bucket.c

### analog

`static void analog(bq_t *k, float b0, float b1, float b2, float a0, float a1, float a2)`  (line 41)

- **needs**: a stage's numbers in s, a2 not all 0
- **gives**: the same filter for 44.1 kHz (bilinear)
- **touches**: the filter at k
- **fails**: never for real parts
- calls: nothing of ours

### seconds

`static float seconds(const float *p, uint32_t beat)`  (line 49)

- **needs**: beat the length of a beat in ms
- **gives**: the delay in seconds, from the knob or the note
- **touches**: nothing
- **fails**: held within 0.02 and the most there is; longer notes are halved until they fit
- calls: clampf, note_ms

### aim

`static void aim(const float *p, float *q)`  (line 58)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, dsp_exp2, k01, taper_log

### filters

`static void filters(const float *p)`  (line 82)

- **needs**: p the live knobs
- **gives**: the filters stand at the knob, moving there over some blocks
- **touches**: S.b, S.filt
- **fails**: never
- calls: analog, bq_low, clampf

### wipe

`static void wipe(const float *p, uint32_t beat)`  (line 104)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: seconds, zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 125)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the bucket brigade and tape echoes from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, analog, filters, wipe

### run

`static void run(const float *p, uint32_t beat)`  (line 146)

- **needs**: once a block
- **gives**: the medium has moved on: speed by Time, swayed
- **touches**: S, key_
- **fails**: never
- calls: clampf, k01, noise, seconds, turns, wave

### head

`static void head(float *restrict o)`  (line 168)

- **needs**: run(); once a block
- **gives**: 64 samples read where the medium arrives now
- **touches**: the 64 numbers at o, S.j, S.f
- **fails**: silence where nothing was written yet
- calls: clampf, lag4

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 197)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the bucket brigade and tape echoes; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it stops, or with Trail lets its echoes ring on; another n than 64 does nothing
- calls: aim, bq_block, clampf, ctl, down2, dsp_exp2, filters, ftanh, head, run, sane, up2, wipe, zero

## effects/fx/burst.c

### wipe

`static void wipe(uint32_t some)`  (line 22)

- **needs**: nothing
- **gives**: up to some more samples of the long memory are cleared; S.clean says how far it got
- **touches**: its own memory
- **fails**: never
- calls: zero

### design

`static void design(const float *p)`  (line 33)

- **needs**: p the live knobs
- **gives**: everything the block needs that depends on them; worked out only when one moved
- **touches**: the numbers it keeps
- **fails**: every knob is held within its range
- calls: clampf, dsp_exp2, flog2, fsqrt, k01, noise

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 61)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the reverbs that are no rooms from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: design, k01, wipe, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 73)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the reverbs that are no rooms; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 6 starts it anew; switched off it stops, or with Trail lets its echoes ring on; another n than 64 does nothing
- calls: clampf, ctl, design, dsp_bits, ftanh, hz_pole, k01, sane, taps, turns, two_get, two_put, wave, wipe, zero

## effects/fx/buscomp.c

### aim

`static void aim(const float *p, float *q)`  (line 13)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, db2lin, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 19)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the bus compressor from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### sw

`INL int sw(float x, float top)`  (line 26)

- **needs**: nothing
- **gives**: a switch knob's position
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 28)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the bus compressor; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number starts it anew; switched off it changes nothing and rests
- calls: aim, clampf, ctl, dsp_exp2, hz_pole, sane, sw

## effects/fx/cab.c

### take

`static void take(int s, const float *h)`  (line 36)

- **needs**: s 0 or 1; HEAD + TAIL samples at h
- **gives**: that response is ready to be played
- **touches**: A[s], B[s]
- **fails**: never; takes long: for a start or a change
- calls: conv_ir

### load

`static void load(int s, const ir_t *q)`  (line 38)

- **needs**: s 0 or 1; q a cabinet of ours
- **gives**: as take()
- **touches**: room, A[s], B[s]
- **fails**: never
- calls: take

### rates

`static void rates(void)`  (line 46)

- **needs**: conv_init()
- **gives**: which bins of the fast and the slow transform belong together, and the filter between
- **touches**: quarter, LP, room
- **fails**: never
- calls: conv_ir

### plain

`static __attribute__((noinline)) void plain(const int32_t *x)`  (line 61)

- **needs**: 1024 samples of 24 bits at x
- **gives**: a plain impulse response in our form, as loud as ours
- **touches**: M (used as scratch), S.own
- **fails**: a silent one stays silent
- calls: clampf, dsp_sincos, take

### wipe

`static void wipe(void)`  (line 96)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### cab_of

`static int cab_of(float v)`  (line 104)

- **needs**: nothing
- **gives**: which of our cabinets Cab B names
- **touches**: nothing
- **fails**: -1 for none or one that is not ours
- calls: clampf

### aim

`static void aim(const float *p, float *q)`  (line 109)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: cab_of, clampf, k01

### filters

`static void filters(const float *p, int all)`  (line 113)

- **needs**: p the live knobs; all 1: jump
- **gives**: cuts and resonance stand or move towards the knobs
- **touches**: S.res, S.lo, S.hi, S.k
- **fails**: never
- calls: bq_high, bq_low, bq_peak, clampf

### start

`static void start(const float *params)`  (line 130)

- **needs**: ctl() has loaded the cabinets
- **gives**: the cabinet as just switched on
- **touches**: ST, S, M, A[1], B[1]
- **fails**: never
- calls: aim, cab_of, filters, load, wipe

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 141)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the address of the chosen cabinet's samples
- **gives**: the speaker cabinet from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: conv_init, load, plain, rates, start, zero

### again

`static __attribute__((noinline)) void again(float *restrict x, int row, int off, int n)`  (line 167)

- **needs**: n rows
- **gives**: the first four numbers of each row stand at off too, so that a ring can be read straight through
- **touches**: x
- **fails**: never
- calls: nothing of ours

### down

`static __attribute__((noinline)) void down(const float *restrict X, int xs, float *restrict D)`  (line 175)

- **needs**: rates(); a transform at X
- **gives**: it at a quarter of the rate
- **touches**: D
- **fails**: never
- calls: zero

### up

`static __attribute__((noinline)) void up(const float *restrict U, float *restrict Y)`  (line 187)

- **needs**: rates()
- **gives**: the slow transform added to the fast one
- **touches**: Y
- **fails**: never
- calls: nothing of ours

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 198)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the speaker cabinet; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: again, aim, bq_block, bq_two, cab_of, clampf, conv16_in, conv16_out, conv64_in, conv64_out, conv_mac, down, filters, frsqrt, ftanh, hz_pole, load, sane, start, up, wipe

## effects/fx/chip.c

### analog

`static void analog(bq_t *k, float b0, float b1, float b2, float a0, float a1, float a2)`  (line 37)

- **needs**: a stage's numbers in s, a2 not all 0
- **gives**: the same filter for 44.1 kHz (bilinear)
- **touches**: the filter at k
- **fails**: never for real parts
- calls: nothing of ours

### seconds

`static float seconds(const float *p, uint32_t beat)`  (line 45)

- **needs**: beat the length of a beat in ms
- **gives**: the delay in seconds, from the knob or the note
- **touches**: nothing
- **fails**: held within 0.02 and the most there is; longer notes are halved until they fit
- calls: clampf, note_ms

### aim

`static void aim(const float *p, float *q)`  (line 54)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### filters

`static void filters(const float *p)`  (line 71)

- **needs**: p the live knobs
- **gives**: the filters stand at the knob and version
- **touches**: S.b, S.filt, S.ver
- **fails**: never
- calls: analog, clampf, k01

### wipe

`static void wipe(const float *p, uint32_t beat)`  (line 123)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: seconds, zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 139)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the echoes of one delay chip from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, filters, wipe

### run

`static void run(const float *p, uint32_t beat)`  (line 157)

- **needs**: once a block
- **gives**: the medium has moved on: speed by Time, swayed
- **touches**: S, key_
- **fails**: never
- calls: clampf, seconds, turns

### head

`static void head(float *restrict o)`  (line 167)

- **needs**: run(); once a block
- **gives**: 64 samples read where the medium arrives now
- **touches**: the 64 numbers at o, S.j, S.f
- **fails**: silence where nothing was written yet
- calls: clampf, lag4

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 192)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the echoes of one delay chip; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it stops, or with Trail lets its echoes ring on; another n than 64 does nothing
- calls: aim, bq_block, clampf, ctl, dsp_exp2, filters, ftanh, head, noise, run, sane, wipe, zero

## effects/fx/chord.c

### targets

`static void targets(const float *p, float *s)`  (line 31)

- **needs**: p the live knobs, s room for two
- **gives**: how many half tones each voice is to be off
- **touches**: s
- **fails**: knobs beyond their range are cut to it
- calls: clampf, k01

### aim

`static void aim(const float *p, float *q)`  (line 36)

- **needs**: p the live knobs, q room for the levels
- **gives**: the levels and shares the transposer glides to
- **touches**: q
- **fails**: knobs beyond their range are cut to it
- calls: clampf, k01

### wipe

`static void wipe(void)`  (line 37)

- **needs**: nothing
- **gives**: the transposer silent, its levels kept
- **touches**: its lines and filters
- **fails**: never
- calls: zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 45)

- **needs**: the main loop, the sound faded out; params the block's knobs, word: the length of a beat in ms
- **gives**: the transposer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, targets, wipe

### match

`static __attribute__((noinline)) float match(float from, float lo, float hi, float *like)`  (line 56)

- **needs**: from, lo and hi samples back in the line, lo below hi
- **gives**: the place between lo and hi whose wave looks most like the one at from, between samples; like: how much, 0 to 1
- **touches**: like, its own scratch
- **fails**: silence gives lo; the search is cut to SPAN
- calls: clampf, frsqrt

### read

`static int read(reader_t *v, float to, int hit, int wait, float *restrict y)`  (line 103)

- **needs**: v a reader with a place in the line; hit: a new pick; wait: the other voice has searched in this block; y room for a block
- **gives**: the block read at the pitch to; a jump planned and cross-faded where one is due; 1 when it searched
- **touches**: v, y
- **fails**: a place outside the line is cut to it
- calls: clampf, dsp_exp2, frsqrt, match, tap

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 146)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs; ctl() before
- **gives**: the block played through the transposer; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and rests
- calls: aim, clampf, ctl, dsp_exp2, hz_pole, read, sane, targets, wipe

## effects/fx/clarity.c

### aim

`static void aim(const float *p, float *q)`  (line 11)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 18)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the enhancer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### sw

`INL int sw(float x)`  (line 25)

- **needs**: nothing
- **gives**: a switch knob's position
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 27)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the enhancer; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, bq_block, clampf, ctl, sane, sw, zero

## effects/fx/comp.c

### aim

`static void aim(const float *p, float *q)`  (line 24)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, db2lin, dsp_exp2, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 33)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: see the function
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 40)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, db2lin, dsp_exp2, flog2, fsqrt, ftanh, hz_pole, k01, sane, sec_pole

## effects/fx/dehum.c

### start

`static void start(const float *p)`  (line 13)

- **needs**: p the live knobs
- **gives**: the hum remover from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: k01, zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 21)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the hum remover from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: start

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 22)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the hum remover; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: clampf, db2lin, dsp_exp2, dsp_sincos, k01, sane, start

## effects/fx/digital.c

### delays

`static void delays(const float *p, uint32_t beat, float *t)`  (line 24)

- **needs**: beat in ms
- **gives**: both delays in samples
- **touches**: the two numbers at t
- **fails**: held within 20 ms and 4 s; longer notes are halved
- calls: clampf, note_ms

### wipe

`static void wipe(void)`  (line 37)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: nothing of ours

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 38)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the digital delays from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: delays, k01, wipe, zero

### get

`static void get(const float *restrict l, float d0, float d1, float *restrict o)`  (line 54)

- **needs**: d0, d1 the delay at the block's start and end
- **gives**: 64 samples read there, none from before the line was cleared
- **touches**: the 64 numbers at o
- **fails**: silence where nothing was written yet
- calls: tap, taps

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 69)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the digital delays; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 6 starts it anew; switched off it stops, or with Trail lets its echoes ring on; another n than 64 does nothing
- calls: clampf, ctl, delays, ftanh, get, hz_pole, k01, sane, sec_pole, tap, turns, wave, wipe

## effects/fx/dual_phaser.c

### aim

`static void aim(const float *p, float *q)`  (line 26)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, dual_feed, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 41)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: see the function
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### row

`static __attribute__((noinline)) void row(chain_t *restrict c, const int stages, float a, float b, float fb, float dfb, float dry, float ddry, float wet, float dwet, const float *restrict in, float *restrict o)`  (line 50)

- **needs**: a, b the sweep at the block's start and end (log2 Hz)
- **gives**: the block through that many stages, its feedback solved exactly
- **touches**: o, the chain at c
- **fails**: never for a feedback below 1
- calls: clampf, dsp_exp2, dsp_sincos, ftanh

### triangle

`INL float triangle(uint32_t ph)`  (line 88)

- **needs**: nothing
- **gives**: a triangle, -1 to 1
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 90)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, db2lin, dual_lamp, flog2, k01, rate_hz, row, sane, sec_pole, triangle, turns, wave

## effects/fx/early_verb.c

### wipe

`static void wipe(uint32_t some)`  (line 48)

- **needs**: nothing
- **gives**: up to some more samples of the long memory are cleared; S.clean says how far it got
- **touches**: its own memory
- **fails**: never
- calls: zero

### still

`static void still(void)`  (line 59)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### pole

`static float pole(float m, float c)`  (line 65)

- **needs**: m gain at the frequency whose cosine is c, 0 to 1
- **gives**: the one pole low pass that has it
- **touches**: nothing
- **fails**: 0 (no filter) for m 1
- calls: fsqrt

### places

`static int places(int prog, float x)`  (line 74)

- **needs**: prog a program
- **gives**: a length of the original at our rate
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### design

`static void design(const float *p, int full)`  (line 77)

- **needs**: p the live knobs
- **gives**: everything the block needs that depends on them; worked out only when one moved
- **touches**: the numbers it keeps
- **fails**: every knob is held within its range
- calls: clampf, dsp_bits, dsp_exp2, dsp_sincos, fsqrt, k01, pole

### convert

`INL float convert(float x)`  (line 116)

- **needs**: nothing
- **gives**: x as a 12 bit converter with a range switch gives it
- **touches**: nothing
- **fails**: held within 2
- calls: clampf, dsp_bits, dsp_float

### from

`static __attribute__((noinline)) void from(const float *l, uint32_t mask, uint32_t k, float *restrict o)`  (line 126)

- **needs**: a ring of mask + 1
- **gives**: M samples from k on, over its end too
- **touches**: the M numbers at o
- **fails**: never
- calls: nothing of ours

### add

`static __attribute__((noinline)) void add(const float *l, uint32_t mask, uint32_t k, float g, float *restrict o)`  (line 139)

- **needs**: as from()
- **gives**: g times those added
- **touches**: o
- **fails**: never
- calls: nothing of ours

### allpass

`static __attribute__((noinline)) void allpass(float *l, uint32_t mask, uint32_t n, float g, float *restrict x)`  (line 152)

- **needs**: n not shorter than a block
- **gives**: the block through an all-pass of that length
- **touches**: the ring l, x
- **fails**: never
- calls: from

### trip

`static __attribute__((noinline)) void trip(float *sa, float *sb, float c, float lsc, float g, float dg, float bs, float ds, float *restrict x)`  (line 164)

- **needs**: what a loop loses in a round
- **gives**: low pass, bass shelf and gain on one line's block
- **touches**: x, the states
- **fails**: never
- calls: nothing of ours

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 179)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the first digital reverbs from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: clampf, design, k01, wipe, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 199)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the first digital reverbs; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 6 starts it anew; switched off it stops, or with Trail lets its echoes ring on; another n than 64 does nothing
- calls: add, allpass, bq_block, bq_low, clampf, convert, ctl, design, down2, from, k01, noise, places, sane, still, taps, trip, turns, up2, wave, wipe

## effects/fx/echoes.c

### samples

`static float samples(const float *p, uint32_t beat, float most)`  (line 70)

- **needs**: most: the longest delay in ms
- **gives**: the delay in samples from knob or note
- **touches**: nothing
- **fails**: held; longer notes are halved until they fit
- calls: clampf, note_ms

### get

`static __attribute__((noinline)) void get(const float *restrict l, float d0, float d1, float *restrict o)`  (line 80)

- **needs**: d0, d1 the delay at the block's start and end
- **gives**: 64 samples read there, none from before the line was cleared
- **touches**: the 64 numbers at o
- **fails**: silence where nothing was written yet
- calls: tap, taps

### reader

`static void reader(int k, const float *restrict l, float to, float *restrict o)`  (line 93)

- **needs**: k 0 or 1, to the delay wanted
- **gives**: 64 samples of the line, the delay gliding there
- **touches**: the 64 numbers at o, ST.d[k]
- **fails**: a delay under a block jumps to the shortest that can be read
- calls: clampf, get

### glide

`static float glide(int k, float to, float *step)`  (line 103)

- **needs**: k a place in ST.par
- **gives**: the value at the block's start, at step what it moves by in each sample
- **touches**: ST.par[k], the number at step
- **fails**: never
- calls: nothing of ours

### limit

`INL float limit(float x)`  (line 109)

- **needs**: nothing
- **gives**: x, bent softly from about 3 on
- **touches**: nothing
- **fails**: never
- calls: ftanh

### at

`INL uint32_t at(int i)`  (line 110)

- **needs**: i 0 to 63
- **gives**: the place in the line for sample i of this block
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### wipe

`static void wipe(void)`  (line 112)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### shelf

`INL void shelf(bq_t *k, float num, float den)`  (line 121)

- **needs**: den above 0
- **gives**: a filter that lifts or lowers the highs, from its time constants
- **touches**: the filter at k
- **fails**: never
- calls: nothing of ours

### compact

`static void compact(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])`  (line 126)

- **needs**: x the input, t the delay
- **gives**: its filters, compander and 12 bits
- **touches**: y, line, ST
- **fails**: never
- calls: at, bq_block, bq_low, clampf, dsp_exp2, glide, k01, limit, reader, shelf, turns

### top

`INL float top(float bw)`  (line 192)

- **needs**: nothing
- **gives**: how far a one pole filter for that bandwidth moves each sample
- **touches**: nothing
- **fails**: 1 for the full width
- calls: dsp_exp2, hz_pole

### way

`static void way(const float *p, float t, float bits, way_t *w)`  (line 195)

- **needs**: p the live knobs
- **gives**: what the two later models share: delay, sway, steps, hold and feedback
- **touches**: the values at w, S.ph, ST.par
- **fails**: never
- calls: clampf, dsp_exp2, glide, k01, turns

### fetch

`static void fetch(int s, const way_t *w, float *restrict r)`  (line 204)

- **needs**: way()
- **gives**: 64 samples of side s
- **touches**: the 64 numbers at r
- **fails**: as get()
- calls: reader

### chain

`static __attribute__((noinline)) void chain(const bq_t *k, int n, float (*restrict z)[2], float *restrict v)`  (line 209)

- **needs**: m filters at k with their memories at z
- **gives**: the block of 64 went through them one after the other, in place
- **touches**: x, the memories at z
- **fails**: never
- calls: bq_block

### rk

`static __attribute__((noinline)) void rk(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])`  (line 215)

- **needs**: x the input, t the delay
- **gives**: see the function
- **touches**: y, line, ST
- **fails**: never
- calls: at, bq_run, chain, clampf, dsp_exp2, fetch, glide, hz_pole, top, way

### eight_bit

`static __attribute__((noinline)) void eight_bit(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])`  (line 253)

- **needs**: x the input, t the delay
- **gives**: see the function
- **touches**: y, line, ST
- **fails**: never
- calls: at, bq_run, chain, clampf, dsp_exp2, fetch, ftanh, top, way

### voice

`static void voice(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])`  (line 303)

- **needs**: with RACK
- **gives**: the block of the chosen model; another model begins from rest
- **touches**: y, line, ST
- **fails**: never
- calls: clampf, zero

### tube

`INL float tube(float c)`  (line 311)

- **needs**: nothing
- **gives**: a tube stage's curve
- **touches**: nothing
- **fails**: never
- calls: ftanh

### twice

`static __attribute__((noinline)) void twice(int k, float *restrict v, float g0, float dg, float n0, float dn)`  (line 313)

- **needs**: k which stage; g0, n0 gain before and behind, moving by dg, dn
- **gives**: the block through it at twice the rate
- **touches**: v, ST.up, ST.dn
- **fails**: never
- calls: down2, tube, up2

### voice#2

`static void voice(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])`  (line 322)

- **needs**: with DRUM or OIL
- **gives**: the block of the drum with its heads, or of the oil can
- **touches**: y, line, ST
- **fails**: never
- calls: at, bq_block, bq_high, bq_low, clampf, db2lin, dsp_exp2, fsqrt, glide, hz_pole, k01, limit, noise, reader, turns, twice, wave

### voice#3

`static void voice(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])`  (line 455)

- **needs**: with TAPS
- **gives**: the block of a delay with up to eight taps
- **touches**: y, line, ST
- **fails**: never
- calls: at, clampf, fsqrt, glide, hz_pole, k01, limit, reader, turns, wave

### seek

`static __attribute__((noinline)) float seek(const float *restrict l, uint32_t w, float now, float next)`  (line 503)

- **needs**: two places in the line
- **gives**: how much further the second must be read so that the wave fits
- **touches**: nothing
- **fails**: 0 when nothing fits
- calls: nothing of ours

### doubler

`static void doubler(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])`  (line 520)

- **needs**: x the input, t the delay
- **gives**: see the function
- **touches**: y, line, ST
- **fails**: never
- calls: at, bq_block, bq_low, clampf, dsp_exp2, glide, hz_pole, k01, limit, reader, tap

### voice#4

`static void voice(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])`  (line 572)

- **needs**: with SHIFT
- **gives**: the block of a delay that changes pitch or runs backwards
- **touches**: y, line, ST
- **fails**: never
- calls: at, clampf, doubler, dsp_exp2, glide, hz_pole, k01, limit, reader, seek, tap

### voice#5

`static void voice(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])`  (line 625)

- **needs**: with SWEEP
- **gives**: the block of a delay with a moving filter in its loop
- **touches**: y, line, ST
- **fails**: never
- calls: at, clampf, dsp_exp2, dsp_sincos, fsqrt, glide, k01, limit, noise, reader, turns, wave

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 675)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the delays with a character from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: k01, wipe

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 684)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the delays with a character; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 6 starts it anew; switched off it stops, or with Trail lets its echoes ring on; another n than 64 does nothing
- calls: clampf, ctl, frsqrt, k01, samples, sane, twice, voice, wipe

## effects/fx/foam_drum.c

### speed

`static float speed(const float *p)`  (line 14)

- **needs**: nothing
- **gives**: how fast the drum shall turn, in Hz
- **touches**: nothing
- **fails**: 0: stopped
- calls: clampf

### aim

`static void aim(const float *p, float *q)`  (line 19)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, db2lin, k01

### wipe

`static void wipe(void)`  (line 24)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 31)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: see the function
- **touches**: all of its memory
- **fails**: never
- calls: aim, speed, wipe, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 44)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, bq_block, bq_low, clampf, ctl, down2, dsp_exp2, fsqrt, ftanh, sane, speed, taps, turns, up2, wave, wipe

## effects/fx/freeze.c

### start

`static void start(const float *p)`  (line 21)

- **needs**: p the live knobs
- **gives**: the freezer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: clampf, hz_pole, zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 29)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the freezer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: start

### circle

`INL void circle(float t, float *s, float *c)`  (line 31)

- **needs**: t 0 to 1
- **gives**: sine and cosine of t turns
- **touches**: the two numbers
- **fails**: held at the ends
- calls: clampf, dsp_sincos

### frac

`INL float frac(float t)`  (line 37)

- **needs**: nothing
- **gives**: t without its whole turns
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### power

`INL float power(int i)`  (line 38)

- **needs**: i a line of the spectrum
- **gives**: its strength squared
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### rev

`INL uint32_t rev(uint32_t k)`  (line 39)

- **needs**: k below 4096
- **gives**: its 12 bits in turned order
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### fft_some

`static int fft_some(float sign)`  (line 51)

- **needs**: a job of that kind began
- **gives**: a part of the transform; 1 when it is done
- **touches**: z, S.stage, S.idx
- **fails**: 0: go on in the next block
- calls: nothing of ours

### next

`static void next(int job)`  (line 68)

- **needs**: nothing
- **gives**: that job begins
- **touches**: S.job, S.idx, S.stage
- **fails**: never
- calls: nothing of ours

### work

`static void work(float move)`  (line 70)

- **needs**: once a block
- **gives**: a small part of the job under way, so that no block costs much
- **touches**: the work memory, S
- **fails**: never
- calls: circle, clampf, fft_some, flog2, frac, next, noise, power, rev

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 155)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the freezer; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: clampf, db2lin, hz_pole, k01, next, sane, start, work

## effects/fx/gates.c

### rest

`static void rest(int open)`  (line 20)

- **needs**: nothing
- **gives**: the gates without a memory of the sound, open or shut
- **touches**: all of its memory
- **fails**: never
- calls: zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 27)

- **needs**: the main loop, the sound faded out; params the block's knobs, word: the length of a beat in ms
- **gives**: the gate from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: rest

### split

`static void split(const float *p)`  (line 35)

- **needs**: p the live knobs
- **gives**: the crossovers a tenth of the way nearer to Split 1 and 2
- **touches**: S.k, ST.f1, ST.f2
- **fails**: knobs beyond their range are cut to it
- calls: bq_high, bq_low, clampf

### bands

`static void bands(float z[10][2], float *restrict lo, float *restrict md, float *restrict hi)`  (line 46)

- **needs**: z the filters' memory of one signal; lo holds the signal
- **gives**: it parted in three that add up flat
- **touches**: z, lo, md, hi
- **fails**: never
- calls: bq_block, bq_two

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 57)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs, key the clean guitar; ctl() before
- **gives**: the block played through the gate; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 30,000 starts it anew; switched off it changes nothing and rests
- calls: bands, clampf, ctl, db2lin, dsp_exp2, flog2, lin2db, rest, sane, split

## effects/fx/gem.c

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 17)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: see the function
- **touches**: all of its memory
- **fails**: never
- calls: zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 24)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: clampf, ctl, dsp_exp2, k01, sane, vac_k, vac_step

## effects/fx/glitch.c

### start

`static void start(const float *p)`  (line 12)

- **needs**: p the live knobs
- **gives**: the glitcher from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: clampf, k01, zero

### jump

`static void jump(int live, float pos, float spd)`  (line 18)

- **needs**: spd a speed, 0 not
- **gives**: the reading head goes on from pos, faded over from the old one
- **touches**: ST.pos, ST.spd, S.live, ST.x
- **fails**: never
- calls: nothing of ours

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 23)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the glitcher from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: start

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 24)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the glitcher; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 6 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: clampf, dsp_exp2, jump, k01, noise, note_ms, sane, start, tap

## effects/fx/grains.c

### aim

`static void aim(const float *p, float *q)`  (line 16)

- **needs**: p the live knobs, q room for the levels
- **gives**: the levels and shares the cloud glides to
- **touches**: q
- **fails**: knobs beyond their range are cut to it
- calls: clampf, k01

### wipe

`static void wipe(uint32_t some)`  (line 21)

- **needs**: S.clean words are clean already
- **gives**: up to some more words of the line cleared
- **touches**: line, S.clean
- **fails**: nothing left: does nothing
- calls: zero

### rest

`static void rest(const float *params)`  (line 26)

- **needs**: params the live knobs
- **gives**: no piece playing, levels at the knobs, the line to be cleared
- **touches**: all of its memory but the line
- **fails**: never
- calls: aim, zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 34)

- **needs**: the main loop, the sound faded out; params the block's knobs, word: the length of a beat in ms
- **gives**: the cloud from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: rest, wipe

### start

`static void start(grain_t *g, const float *p)`  (line 41)

- **needs**: g a place without a piece, p the live knobs
- **gives**: a new piece in it: length, place, speed, direction, side
- **touches**: g, S.seed, S.step
- **fails**: a place too near to the end of the line is moved
- calls: clampf, fsqrt, k01, noise

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 53)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs, key the clean guitar; ctl() before
- **gives**: the block played through the cloud; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and rests
- calls: aim, clampf, ctl, dsp_exp2, frsqrt, ftanh, hz_pole, lag4, noise, note_ms, rest, sane, start, two_get, two_put, wipe

## effects/fx/guitsyn.c

### aim

`static void aim(const float *p, float *q)`  (line 29)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 34)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the guitar synthesizer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### blep

`INL float blep(float t, float dt)`  (line 43)

- **needs**: t, dt 0 to 1
- **gives**: what rounds the corner of a wave there
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### osc

`INL float osc(uint32_t ph, float dt, int w)`  (line 55)

- **needs**: w 0 to 3
- **gives**: saw, square, pulse or sine at that angle, corners rounded
- **touches**: nothing
- **fails**: never
- calls: blep, wave

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 69)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs, key the clean guitar; ctl() before
- **gives**: the block played through the synthesizer; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 6 starts it anew; switched off it changes nothing and rests
- calls: aim, bq_block, bq_high, bq_low, clampf, ctl, db2lin, dsp_exp2, dsp_sincos, flog2, ftanh, k01, osc, sane, sec_pole

## effects/fx/harmony.c

### wipe

`static void wipe(void)`  (line 46)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### shift

`__attribute__((unused)) static float shift(const float *p, int steps)`  (line 62)

- **needs**: S.note the note heard
- **gives**: how many half tones the voice stands above it, within the key
- **touches**: nothing
- **fails**: 0 where the version has fixed steps
- calls: clampf

### aim

`static void aim(const float *p, float *q)`  (line 76)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 98)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the harmonies from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, bq_low, wipe

### match

`static __attribute__((noinline, unused)) float match(float from, float lo, float hi)`  (line 111)

- **needs**: places in the line, from, lo to hi samples back
- **gives**: the place between lo and hi where the wave fits the one at from best
- **touches**: its scratch arrays
- **fails**: the best there is; the cross-fade hides the rest
- calls: clampf

### find

`__attribute__((unused)) static void find(void)`  (line 159)

- **needs**: once a block
- **gives**: a quarter of the search for the note; every fourth time S.note
- **touches**: B, S.lag, S.note
- **fails**: the old note stays when nothing is clear
- calls: clampf, flog2

### speak

`__attribute__((unused)) static int speak(voice_t *v, float to, float glide, float *restrict y, int busy)`  (line 216)

- **needs**: busy 1: another voice searches in this block
- **gives**: a block of voice v, to half tones away; 1 when it searched
- **touches**: y, v
- **fails**: never
- calls: clampf, dsp_exp2, match, tap

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 251)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, key the guitar before the chain, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the harmonies; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, bq_block, clampf, ctl, dsp_exp2, find, ftanh, hz_pole, k01, rate_hz, sane, sec_pole, shift, speak, taps, turns, wave, wipe

## effects/fx/harmtrem.c

### aim

`static void aim(const float *p, float *q)`  (line 16)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 20)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the tremolos from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### lfo

`static float lfo(uint32_t ph, int mode, float shape)`  (line 30)

- **needs**: nothing
- **gives**: the wave of that mode at that angle, 0 to 1
- **touches**: nothing
- **fails**: never
- calls: clampf, dsp_exp2, flog2, wave

### row

`INL void row(const float (*restrict t)[2], float x, float *restrict g, float *restrict b)`  (line 38)

- **needs**: t a table of 33 rows
- **gives**: gain and bend of a tube half at push x
- **touches**: the numbers at g, b
- **fails**: held at the table's ends
- calls: clampf

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 45)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the tremolos; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, frsqrt, hz_pole, k01, lfo, rate_hz, row, sane, turns, vac_k, vac_step

## effects/fx/hiss_filter.c

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 11)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the hiss reducer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: clampf, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 18)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, key the guitar before the chain; ctl() before
- **gives**: the block played through the hiss filter and the turning down, led by the level (model 0) or by the treble in the note (model 1); knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: clampf, ctl, db2lin, dsp_exp2, dsp_sincos, flog2, k01, lin2db, sane, sec_pole

## effects/fx/lofi.c

### aim

`static void aim(const float *p, float *q)`  (line 12)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, db2lin, hz_pole, k01

### start

`static void start(const float *p)`  (line 19)

- **needs**: p the live knobs
- **gives**: the lo-fi machine from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, k01, zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 27)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the lo-fi machine from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: start

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 28)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the lo-fi machine; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, dsp_exp2, ftanh, hz_pole, k01, noise, sane, start, tap, turns, wave

## effects/fx/octave_synth.c

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 17)

- **needs**: the main loop, the sound faded out; knobs and beat are not used
- **gives**: the synthesizer at rest; the first block takes the knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 25)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the four voices, the travelling filter and the new envelope; levels that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew, the filter's memory is held within 30; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: bq_low, bq_run, clampf, ctl, db2lin, dsp_exp2, dsp_sincos, flog2, ftanh, k01, sane, sec_pole

## effects/fx/octaver.c

### bil

`static void bil(bq_t *k, float a1, float a2)`  (line 18)

- **needs**: a1, a2 of a real filter
- **gives**: 1 / (1 + a1 s + a2 s2) for 44.1 kHz
- **touches**: the filter at k
- **fails**: never
- calls: nothing of ours

### three

`static void three(f3_t *f, float c1, float c2, float c3)`  (line 25)

- **needs**: three capacitors above 0
- **gives**: the three poles of the trigger's filter as two sections
- **touches**: the filter at f
- **fails**: 30 steps of Newton, enough for real parts
- calls: bil

### aim

`static void aim(const float *p, float *q)`  (line 33)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 37)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the OC-2 octave divider from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 45)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the OC-2 octave divider; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, bq_block, clampf, ctl, db2lin, sane, three

## effects/fx/passive.c

### at

`INL int at(float x, int top)`  (line 17)

- **needs**: nothing
- **gives**: a switch knob's position
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf

### logpot

`INL float logpot(float x)`  (line 18)

- **needs**: nothing
- **gives**: a volume pot's way, 0 to 1
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf, dsp_exp2

### design

`static __attribute__((noinline)) void design(const float *p)`  (line 20)

- **needs**: p the live knobs
- **gives**: everything the block needs that depends on them, from the coils and capacitors fitted to the maker's curves; worked out only when one moved
- **touches**: the numbers it keeps
- **fails**: every knob is held within its range
- calls: at, fsqrt, k01, logpot

### gains

`static void gains(const float *p, float *q)`  (line 68)

- **needs**: p the live knobs
- **gives**: gain into and out of the amplifier
- **touches**: the two numbers at q
- **fails**: never
- calls: logpot

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 74)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: see the function
- **touches**: all of its memory
- **fails**: never
- calls: clampf, design, gains, zero

### round_off

`INL float round_off(float x)`  (line 84)

- **needs**: nothing
- **gives**: the amplifier: straight to three quarters of its top, then bending
- **touches**: nothing
- **fails**: never beyond its top
- calls: nothing of ours

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 93)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: clampf, ctl, design, down2, gains, round_off, sane, up2

## effects/fx/phases.c

### aim

`static void aim(const float *p, int model, float *q)`  (line 23)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, dual_feed, k01

### wipe

`static void wipe(void)`  (line 43)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 44)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the phasers from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, clampf, wipe

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 54)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the phasers; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, dsp_exp2, dsp_sincos, dual_lamp, flog2, ftanh, k01, rate_hz, sane, turns, wave, wipe

## effects/fx/pickshape.c

### aim

`static void aim(const float *p, float *q)`  (line 10)

- **needs**: p the live knobs, q room for the levels
- **gives**: the levels and shares the shaper glides to
- **touches**: q
- **fails**: knobs beyond their range are cut to it
- calls: clampf, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 11)

- **needs**: the main loop, the sound faded out; params the block's knobs, word: the length of a beat in ms
- **gives**: the shaper from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 18)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs; ctl() before
- **gives**: the block played through the shaper; levels that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and rests
- calls: aim, clampf, ctl, db2lin, ftanh, hz_pole, lin2db, sane, sec_pole

## effects/fx/pickup.c

### want

`static void want(const float *q, float *p)`  (line 24)

- **needs**: q the live knobs
- **gives**: what the two pickups and the cable ask for
- **touches**: the numbers at p
- **fails**: held within the lists
- calls: clampf, db2lin, dsp_exp2, flog2, fsqrt, k01

### make

`static void make(const float *p)`  (line 42)

- **needs**: want()
- **gives**: the filters for it
- **touches**: S.k
- **fails**: never
- calls: bq_peak, clampf, dsp_exp2, dsp_sincos

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 54)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the pickup changer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: make, want, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 63)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the pickup changer; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: bq_block, clampf, ctl, make, sane, want

## effects/fx/pitch.c

### wipe

`static void wipe(void)`  (line 16)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### semis

`static float semis(const float *p)`  (line 24)

- **needs**: nothing
- **gives**: half tones from pedal, heel, toe and fine
- **touches**: nothing
- **fails**: held within +-24 and half a tone
- calls: clampf, k01

### aim

`static void aim(const float *p, float *q)`  (line 29)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 34)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the pitch pedal from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, semis, wipe

### match

`static float match(float from, float lo, float hi)`  (line 44)

- **needs**: places in the line, from, lo to hi samples back
- **gives**: the place between lo and hi where the wave fits the one at from best
- **touches**: its scratch arrays
- **fails**: the best there is; the cross-fade hides the rest
- calls: clampf

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 91)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the pitch pedal; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, dsp_exp2, hz_pole, k01, match, sane, sec_pole, semis, tap, wipe

## effects/fx/pll.c

### audio

`INL float audio(float k)`  (line 23)

- **needs**: nothing
- **gives**: a volume pot's way, 0 to 1
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf, dsp_exp2

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 24)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the phase locked harmonizer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: zero

### far_

`INL float far_(float x)`  (line 34)

- **needs**: x -2 to -1
- **gives**: the outer part of what rounds an edge
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### near_

`INL float near_(float x)`  (line 35)

- **needs**: x -1 to 0
- **gives**: the inner part of it
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### step

`INL void step(float *restrict r, float j, float a)`  (line 37)

- **needs**: a 0 to 1, where in the sample the edge lies
- **gives**: an edge of height j, rounded over four samples
- **touches**: the four numbers at r
- **fails**: never
- calls: far_, near_

### top_

`INL float top_(const float *d, int i, float *h)`  (line 46)

- **needs**: i 1 to LAGS, the comparison at d around it
- **gives**: the highest place near i, on a parabola through three points, and its height in h
- **touches**: nothing but h
- **fails**: a flat or hollow place gives i itself; never more than one step away
- calls: clampf

### pitch

`static float pitch(const float *d)`  (line 54)

- **needs**: d a finished comparison over all shifts
- **gives**: the pitch in turns per sample of 44.1 kHz
- **touches**: nothing
- **fails**: 0 when nothing repeats itself well enough (0.8), or too slowly (below 39 Hz)
- calls: top_

### find

`static void find(const float *buf, float thr)`  (line 87)

- **needs**: the audio interrupt, once a block; buf 64 frames in pairs, thr the height a note must have
- **gives**: one block's share of the pitch finder; after every fifth block the pitch, and whether a note is on
- **touches**: its own memory; buf only read
- **fails**: nothing with a pitch: the last one stays; softer than half of thr: the note is over
- calls: bq_low, bq_run, clampf, pitch

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 145)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the phase locked harmonizer; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: audio, clampf, ctl, db2lin, find, k01, sane, step

## effects/fx/polyoct.c

### filters

`static __attribute__((noinline)) void filters(int b)`  (line 43)

- **needs**: b a multiple of 3
- **gives**: three bands of the bank for 16 samples
- **touches**: A, B, ST.y
- **fails**: never
- calls: nothing of ours

### half_way

`INL void half_way(const float *restrict x, const uint32_t *restrict f, float *restrict y)`  (line 68)

- **needs**: x cosines
- **gives**: cosines of half the angle, the sign carried on by f
- **touches**: y
- **fails**: never
- calls: clampf, frsqrts

### band

`static __attribute__((noinline)) void band(int b, const float *restrict ar, const float *restrict ai, const float *restrict br, const float *restrict bi, const float *restrict dr) float ku, float g1, float g2, float k4)`  (line 86)

- **needs**: filters()
- **gives**: the octaves of band b added to the output
- **touches**: OUT, ST
- **fails**: never
- calls: clampf, dsp_bits, dsp_float, frsqrts, half_way

### wipe

`static void wipe(void)`  (line 188)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### aim

`static void aim(const float *p, float *q)`  (line 201)

- **needs**: p the live knobs, q room for the levels
- **gives**: the levels and shares the bank glides to
- **touches**: q
- **fails**: knobs beyond their range are cut to it
- calls: clampf, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 214)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the polyphonic octaves from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, dsp_exp2, dsp_sincos, wipe

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 236)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs, key the clean guitar; ctl() before
- **gives**: the block played through the bank; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and rests
- calls: aim, band, clampf, down2, dsp_exp2, filters, fsqrt, hz_pole, k01, sane, sec_pole, taps, turns, up2, wave, wipe

## effects/fx/press.c

### aim

`static void aim(const float *p, float *q)`  (line 10)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, db2lin, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 23)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the three band compressor from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### bend

`INL float bend(float over, float knee)`  (line 33)

- **needs**: knee above 0
- **gives**: how much the compressor asks for, bent softly at the threshold
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 35)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the three band compressor; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, bend, bq_block, bq_high, bq_low, clampf, ctl, db2lin, lin2db, sane, sec_pole

## effects/fx/quack.c

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 20)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the envelope filters from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: clampf, zero

### net

`static __attribute__((noinline)) void net(float reso, int range)`  (line 29)

- **needs**: range 0 to 2
- **gives**: the Micro V's linear part, solved for the knobs
- **touches**: S.m
- **fails**: never for real parts
- calls: dsp_exp2

### micro

`static __attribute__((noinline)) void micro(float *restrict y, int n, float ib, float db, const float *restrict g)`  (line 54)

- **needs**: net(); n samples at twice the rate, ib its control current
- **gives**: the Micro V's filter
- **touches**: y, ST.c, ST.x
- **fails**: never
- calls: clampf, ftanh

### wien

`static __attribute__((noinline)) void wien(float *restrict y, int n, float g, float dg, float gain)`  (line 77)

- **needs**: g, gain of the filter as they move
- **gives**: the second circuit's filter with its limits
- **touches**: y, ST.c
- **fails**: never
- calls: clampf

### ladder

`static __attribute__((noinline)) void ladder(float *restrict y, int n, float g, float dg, float k)`  (line 91)

- **needs**: the same
- **gives**: the third circuit's four stages
- **touches**: y, ST.c
- **fails**: never
- calls: ftanh

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 106)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the envelope filters; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: clampf, ctl, db2lin, dsp_exp2, dsp_sincos, fsqrt, half_, ladder, micro, net, sane, sec_pole, vac_k, vac_step, wien

## effects/fx/ringmod.c

### aim

`static void aim(const float *p, float *q)`  (line 21)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, hz_pole, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 26)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the ring modulator from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, clampf, zero

### chain

`INL float chain(const float *restrict a, float *restrict z, float x)`  (line 34)

- **needs**: four sections
- **gives**: a sample through half of the pair that turns by a quarter
- **touches**: z
- **fails**: never
- calls: nothing of ours

### vintage

`static __attribute__((noinline)) void vintage(float *restrict buf, const float *restrict params, int mode, uint32_t ph, uint32_t inc, uint32_t di)`  (line 44)

- **needs**: mode 5 to 7
- **gives**: the block of the old ring modulator (5) or of our driven one, plain (6) or filtered (7), at twice the rate
- **touches**: buf, ST
- **fails**: never
- calls: bq_run, clampf, dsp_exp2, half_, k01, wave

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 89)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the ring modulator; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, chain, clampf, ctl, dsp_exp2, ftanh, k01, sane, turns, vintage, wave

## effects/fx/rotary.c

### targets

`static void targets(const float *p, float *hz)`  (line 18)

- **needs**: p the live knobs
- **gives**: the speeds both rotors shall reach
- **touches**: the numbers at hz
- **fails**: never
- calls: clampf

### knobs

`static void knobs(const float *p, float *q)`  (line 25)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: held within their ranges
- calls: clampf, dsp_exp2, hz_pole, k01

### wipe

`static void wipe(void)`  (line 30)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 37)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the rotary speaker from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: bq_high, bq_low, knobs, targets, wipe

### rotor

`static void rotor(const float *restrict line, int r, const float *restrict q0, const float *restrict q1, float radius, float bright, float dark, float gain0, float gain1, float *restrict out)`  (line 48)

- **needs**: r 0 horn, 1 drum
- **gives**: the block of one rotor in front of both microphones, added
- **touches**: out, ST.y[r], S.ph[r]
- **fails**: never
- calls: clampf, fsqrt, taps, turns, wave

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 89)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the rotary speaker; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: bq_block, clampf, ctl, down2, frsqrt, knobs, rotor, sane, targets, up2, wipe, zero

## effects/fx/sitar.c

### wipe

`static void wipe(void)`  (line 17)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### aim

`static void aim(const float *p, float *q)`  (line 25)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### tune

`static void tune(const float *p)`  (line 30)

- **needs**: p the live knobs
- **gives**: the strings below stand in that key and scale
- **touches**: the strings' lengths, S
- **fails**: nothing when nothing changed
- calls: clampf, dsp_exp2

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 46)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the sitar from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, tune, wipe

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 54)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the sitar; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, dsp_exp2, hz_pole, k01, noise, rate_hz, sane, tap, tune, turns, wipe

## effects/fx/slicer.c

### start

`static void start(const float *p)`  (line 10)

- **needs**: p the live knobs
- **gives**: the slicer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: clampf, k01, zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 16)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the slicer from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: start

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 17)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the slicer; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: clampf, k01, note_ms, sane, sec_pole, start

## effects/fx/sos.c

### wipe

`static void wipe(void)`  (line 13)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### want

`static float want(const float *p, uint32_t beat)`  (line 20)

- **needs**: beat in ms
- **gives**: the length of the loop in samples, in step a whole number of beats
- **touches**: nothing
- **fails**: held within 0.2 and 23 s
- calls: clampf

### aim

`static void aim(const float *p, float *q)`  (line 29)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 34)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the long sound on sound from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, want, wipe

### play

`INL float play(uint32_t w, float d, uint32_t i)`  (line 43)

- **needs**: i a sample of this block
- **gives**: the line d back
- **touches**: nothing
- **fails**: silence for what was before the last clearing
- calls: tap

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 45)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the long sound on sound; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 3e6 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, dsp_exp2, fsqrt, hz_pole, k01, noise, play, sane, turns, want, wave, wipe

## effects/fx/sweep.c

### aim

`static void aim(const float *p, int model, float *q)`  (line 42)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, dsp_exp2, k01

### one

`static void one(bq_t *k, float num, float den)`  (line 62)

- **needs**: den above 0
- **gives**: (1 + num s) / (1 + den s) for 44.1 kHz
- **touches**: the filter at k
- **fails**: never
- calls: nothing of ours

### two

`static void two(bq_t *k, float num, float d1, float d2)`  (line 68)

- **needs**: d1, d2 above 0
- **gives**: the same over two poles
- **touches**: the filter at k
- **fails**: never
- calls: nothing of ours

### wipe

`static void wipe(void)`  (line 75)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 83)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the flangers and choruses from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, clampf, wipe

### knee

`INL float knee(const float *restrict t, float end, float j)`  (line 102)

- **needs**: t a table of 65
- **gives**: the curve, straight on behind its end
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### mx_node

`INL float mx_node(float u, float i)`  (line 114)

- **needs**: u near the solution
- **gives**: by how much the transistor's node misses its balance
- **touches**: nothing
- **fails**: never
- calls: dsp_exp2, flog2

### tri

`INL float tri(uint32_t ph)`  (line 121)

- **needs**: nothing
- **gives**: a triangle, -1 to 1
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 123)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the flangers and choruses; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, bq_block, bq_low, clampf, ctl, dsp_exp2, flog2, ftanh, k01, mx_node, one, rate_hz, sane, tap, taps, tri, turns, two, wave, wipe

## effects/fx/swell.c

### start

`static void start(const float *p)`  (line 13)

- **needs**: p the live knobs
- **gives**: the slow attack from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: clampf, zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 14)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the slow attack from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: start

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 15)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the live knobs, key the clean guitar; ctl() before
- **gives**: the block played through the slow attack; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and rests
- calls: clampf, db2lin, dsp_exp2, flog2, k01, note_ms, sane, start

## effects/fx/tape.c

### wipe

`static void wipe(void)`  (line 15)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### aim

`static void aim(const float *p, float *q)`  (line 22)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, k01

### shape

`static void shape(const float *p, float k)`  (line 29)

- **needs**: k 1: jump, less: glide
- **gives**: the machine's bump and top
- **touches**: S.b and what goes with it
- **fails**: nothing when nothing changed
- calls: bq_low, bq_peak, clampf, dsp_exp2

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 41)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the tape machines from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, clampf, dsp_exp2, k01, shape, wipe

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 54)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the tape machines; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, bq_block, clampf, ctl, down2, dsp_exp2, fsqrt, k01, noise, sane, shape, taps, turns, up2, wave, wipe

## effects/fx/thicken.c

### gains

`static void gains(const float *p, float (*g)[2], float *dry)`  (line 18)

- **needs**: p: the 15 knobs
- **gives**: g: what each copy adds to the left and right side, dry: the untouched sound's part; together they keep the loudness of the guitar alone for copies that do not resemble it
- **touches**: g, dry
- **fails**: nothing: levels and places are held to their ranges
- calls: clampf, dsp_sincos, frsqrt, k01

### wipe

`static void wipe(void)`  (line 31)

- **needs**: nothing
- **gives**: line, state and all-passes empty, clean mark set
- **touches**: line, ST, S.clean
- **fails**: nothing
- calls: zero

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 32)

- **needs**: params and word are not read
- **gives**: everything silent, the four slow waves at their different starts
- **touches**: line, ST, S
- **fails**: nothing
- calls: wipe

### smooth

`static void smooth(float *restrict x, float *restrict a, float *restrict b, const uint8_t *len, float k, uint32_t w)`  (line 41)

- **needs**: x: 64 samples; a, b: two rings of 64 samples; len: two lengths below 64; k: 0 to 0.65; w: place in the rings
- **gives**: x through two all-passes, late by both lengths when k is 0
- **touches**: x, a, b
- **fails**: nothing: |k| below 1 keeps it stable
- calls: nothing of ours

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 49)

- **needs**: buf: 64 stereo samples; params: 15 knobs, any values; enable: on or off; beat for ctl()
- **gives**: dry sound and up to four copies, 2 to 50 ms late; off: buf untouched and everything wiped once
- **touches**: buf, line, ST, S
- **fails**: n other than 64: nothing is done; a state with NaN or beyond 1e4: starts anew
- calls: clampf, ctl, gains, hz_pole, k01, sane, smooth, taps, turns, wave, wipe

## effects/fx/treadle.c

### aim

`static void aim(const float *p, float *q)`  (line 9)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, db2lin, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 14)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the treadle filter from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, k01, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 23)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the treadle filter; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, dsp_exp2, dsp_sincos, flog2, ftanh, k01, sane, sec_pole

## effects/fx/tube_limit.c

### aim

`static void aim(const float *p, float *q)`  (line 13)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, db2lin, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 21)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: see the function
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### softplus

`INL float softplus(float x)`  (line 28)

- **needs**: nothing
- **gives**: log(1 + e to the x)
- **touches**: nothing
- **fails**: never
- calls: dsp_exp2, flog2

### tube

`INL float tube(float v, const float *restrict a, const float *restrict b, float q)`  (line 29)

- **needs**: a, b the rows beside the control voltage, q between them
- **gives**: the tube amplifier's output
- **touches**: nothing
- **fails**: held at the largest swing of the table
- calls: clampf, dsp_exp2

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 40)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, down2, hz_pole, sane, softplus, tube, up2

## effects/fx/two_below.c

### times

`static float times(float v)`  (line 17)

- **needs**: nothing
- **gives**: a factor from 1/4 to 4 for a knob of 0 to 100
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf, dsp_exp2

### aim

`static void aim(const float *p, float *q)`  (line 18)

- **needs**: p the live knobs
- **gives**: levels of the two voices at equal power, gain, output, Follow and the two filters behind
- **touches**: the seven numbers at q
- **fails**: every knob is held within its range
- calls: clampf, db2lin, dsp_sincos, hz_pole, k01, times

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 25)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: see the function
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 32)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block as two voices switched on and off by the note and by half or a quarter of it; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, hz_pole, sane, sec_pole, times

## effects/fx/verb.c

### extra

`static void extra(void)`  (line 86)

- **needs**: nothing
- **gives**: what the third kinds need is cleared
- **touches**: X
- **fails**: never
- calls: zero

### wipe

`static void wipe(uint32_t some)`  (line 108)

- **needs**: nothing
- **gives**: up to some more samples of the long memory are cleared; S.clean says how far it got
- **touches**: its own memory
- **fails**: never
- calls: zero

### still

`static void still(void)`  (line 119)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### pole

`static float pole(float m, float c)`  (line 127)

- **needs**: m gain at the frequency whose cosine is c, 0 to 1
- **gives**: the one pole low pass that has it
- **touches**: nothing
- **fails**: 0 (no filter) for m 1
- calls: fsqrt

### design

`static void design(const float *p, int full)`  (line 133)

- **needs**: p the live knobs
- **gives**: everything the block needs that depends on them; worked out only when one moved
- **touches**: the numbers it keeps
- **fails**: every knob is held within its range
- calls: clampf, dsp_bits, dsp_exp2, dsp_sincos, flog2, fsqrt, hz_pole, k01, pole

### allpass

`static __attribute__((noinline)) void allpass(float *l, uint32_t size, int n, float g, float *restrict x)`  (line 183)

- **needs**: n not shorter than a block
- **gives**: the block through an all-pass of that length
- **touches**: the ring l, x
- **fails**: never
- calls: nothing of ours

### mix

`static __attribute__((noinline)) void mix(float *restrict y, const float *restrict x, float g, int n)`  (line 203)

- **needs**: n samples
- **gives**: g times x added to y
- **touches**: y
- **fails**: never
- calls: nothing of ours

### loss

`static __attribute__((noinline)) void loss(trip_t *restrict p, trip_t *restrict q, float lsc, float *restrict x, float *restrict y)`  (line 215)

- **needs**: two lines
- **gives**: low pass, bass shelf and gain on both, side by side
- **touches**: x, y, both states
- **fails**: never
- calls: nothing of ours

### spread

`static void spread(float *restrict x)`  (line 240)

- **needs**: design()
- **gives**: the block through the chain that spreads the start
- **touches**: x, ST.y, ST.x1
- **fails**: never
- calls: nothing of ours

### shift

`static void shift(float *restrict x, float ratio)`  (line 284)

- **needs**: ratio the pitch
- **gives**: the block at another pitch, by two reading heads
- **touches**: x, gran, S.gp
- **fails**: never
- calls: tap

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 301)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the reverbs from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: design, extra, k01, still, wipe

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable BEAT)`  (line 322)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the block played through the reverbs; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 6 starts it anew; switched off it stops, or with Trail lets its echoes ring on; another n than 64 does nothing
- calls: allpass, clampf, ctl, db2lin, design, dsp_exp2, extra, ftanh, hz_pole, k01, loss, mix, noise, rate_hz, sane, sec_pole, shift, spread, still, taps, turns, wave, wipe

## effects/fx/volume.c

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 13)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the volume pedal from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: nothing of ours

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict p, const float *key, const uint8_t *restrict enable)`  (line 18)

- **needs**: the audio interrupt; buf n frames in pairs
- **gives**: the volume, highs turned down less, gliding there
- **touches**: buf, st
- **fails**: states that make no sense begin at silence; switched off it changes nothing
- calls: nothing of ours

## effects/fx/vowel.c

### aim

`static void aim(const float *p, float *q)`  (line 13)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf, db2lin, k01

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 18)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: the talking filter from rest, at these knobs without a glide
- **touches**: all of its memory
- **fails**: never
- calls: aim, zero

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 25)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, key the guitar before the chain; ctl() before
- **gives**: the block played through the talking filter; knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 4 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, clampf, ctl, down2, dsp_exp2, dsp_sincos, flog2, fsqrt, ftanh, k01, sane, sec_pole, turns, up2, wave

## effects/fx/widener.c

### wipe

`static void wipe(void)`  (line 18)

- **needs**: nothing
- **gives**: the memory is silent, knobs and clocks stay
- **touches**: its own memory
- **fails**: never
- calls: zero

### aim

`static void aim(const float *p, float *q)`  (line 24)

- **needs**: p the live knobs
- **gives**: what the block needs of them
- **touches**: the numbers at q
- **fails**: every knob is held within its range
- calls: clampf

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 30)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: see the function
- **touches**: all of its memory
- **fails**: never
- calls: aim, wipe

### tri

`INL float tri(uint32_t ph)`  (line 38)

- **needs**: nothing
- **gives**: a triangle, -1 to 1
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### chain

`static __attribute__((noinline)) void chain(const bq_t *k, int m, float *z, float *x)`  (line 39)

- **needs**: m filters at k with their memories at z
- **gives**: the block of 64 went through them one after the other, in place
- **touches**: x, the memories at z
- **fails**: never
- calls: bq_block

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 45)

- **needs**: the audio interrupt; buf 64 frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: knobs that moved are glided to
- **touches**: buf, its own memory
- **fails**: a state that is no number or beyond 10 to the 5 starts it anew; switched off it changes nothing and starts from rest when it comes on; another n than 64 does nothing
- calls: aim, chain, clampf, ctl, ftanh, sane, taps, tri, turns, wipe, zero

## effects/gate/gate.c

### log2f_

`INL float log2f_(float x)`  (line 46)

- **needs**: x above 0
- **gives**: log2(x) within 0.01
- **touches**: nothing
- **fails**: wrong for 0 or less: not asked
- calls: dsp_bits, dsp_float

### db

`INL float db(float x)`  (line 53)

- **needs**: nothing
- **gives**: a factor from dB
- **touches**: nothing
- **fails**: never
- calls: dsp_exp2

### pole

`INL float pole(float ms)`  (line 54)

- **needs**: ms above 0
- **gives**: a one pole filter's step for that time
- **touches**: nothing
- **fails**: never
- calls: dsp_exp2

### svf

`static void svf(svf_t *f, float hz)`  (line 56)

- **needs**: hz below half the rate
- **gives**: a second order filter without a peak
- **touches**: f
- **fails**: never
- calls: dsp_sincos

### svf_run

`INL float svf_run(const svf_t *f, float *z1, float *z2, float x, int high)`  (line 67)

- **needs**: svf()
- **gives**: a sample through it, the highs or the lows
- **touches**: z1, z2
- **fails**: never
- calls: nothing of ours

### design

`static void design(const float *p)`  (line 75)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: clampf, db, pole, svf

### rest

`static void rest(int open)`  (line 89)

- **needs**: open 0 or 1
- **gives**: the gate as it stands before the first sound: shut, or open for 50 ms so that a ringing note is not cut
- **touches**: the state in S
- **fails**: never
- calls: nothing of ours

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 102)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: the noise gate from rest, at these knobs without a glide
- **touches**: all of its state
- **fails**: never
- calls: design, rest

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 109)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs, key the guitar before the chain; ctl() before
- **gives**: the block played through the noise gate; the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it lets the sound through and stands ready, open; n as given
- calls: clampf, design, dsp_bits, dsp_exp2, log2f_, rest, svf_run

## effects/geq/geq.c

### clear_state

`static void clear_state(void)`  (line 94)

- **needs**: nothing
- **gives**: the filters are silent
- **touches**: S.z (Dyn EQ: also the follower)
- **fails**: never
- calls: nothing of ours

### clampf

`static float clampf(float x, float lo, float hi)`  (line 103)

- **needs**: lo not above hi
- **gives**: x held within lo and hi
- **touches**: nothing
- **fails**: not a number gives lo
- calls: nothing of ours

### band_f0

`static float band_f0(int b, float low)`  (line 110)

- **needs**: b below NB
- **gives**: the band's frequency, moved with the lowest string
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### design

`static void design(int b, float low, float db)`  (line 115)

- **needs**: b below NB
- **gives**: the band's filter
- **touches**: S.k[b]
- **fails**: never
- calls: band_f0, dsp_peaking, dsp_shelf

### resp

`static float resp(int i, int j, float A)`  (line 125)

- **needs**: i, j below NB
- **gives**: what band j adds at band i's place, in dB
- **touches**: nothing
- **fails**: never
- calls: eq_peak_db, eq_shelf_db

### setup

`static void setup(float low)`  (line 132)

- **needs**: low 30 to 110 Hz
- **gives**: the bands' places and the solved matrix of how they lean on each other
- **touches**: S.tf, S.tc, S.lu, S.piv
- **fails**: never: the diagonal is the largest
- calls: band_f0, dsp_db_to_A, eq_tan_half, resp

### step

`static void step(const float *tgt, float low)`  (line 172)

- **needs**: setup()
- **gives**: one step of the gains towards those that together give the curve asked for
- **touches**: S.g
- **fails**: never
- calls: clampf, design, dsp_db_to_A, resp

### update

`static void update(const float *params, int full)`  (line 206)

- **needs**: full 1: all
- **gives**: what hangs on knobs that moved is worked out anew
- **touches**: S.p and the filters
- **fails**: every knob is held within its range; nothing moved: nothing done
- calls: clampf, design, dsp_bits, setup, step

### level_of

`static float level_of(const float *params)`  (line 257)

- **needs**: params the live knobs
- **gives**: the Level knob as a factor
- **touches**: nothing
- **fails**: held within +-15 dB
- calls: clampf, dsp_exp2

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 262)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: the graphic equalizer from rest, at these knobs without a glide
- **touches**: all of its state
- **fails**: never
- calls: clear_state, level_of, update

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 273)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the graphic equalizer; the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; n as given
- calls: clear_state, dsp_tdf2_run, level_of, update

## effects/glassy_drive/glassy_drive.c

### highpass

`static void highpass(float *h, float gr)`  (line 90)

- **needs**: gr = 2 C R / T, above 0
- **gives**: a one pole high pass's numbers
- **touches**: h[0], h[1]
- **fails**: never
- calls: nothing of ours

### hp

`INL float hp(float *h, float x)`  (line 96)

- **needs**: highpass()
- **gives**: a sample through it
- **touches**: h[2]
- **fails**: never
- calls: nothing of ours

### guess

`static void guess(float *v, float va)`  (line 104)

- **needs**: va the supply
- **gives**: where the solver of the first circuit begins
- **touches**: v
- **fails**: never
- calls: clog2, clog2d, cmax, fsqrt

### design

`static void design(const float *p, int full)`  (line 114)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: clampf, clear, guess, highpass, net_begin, net_bjt, net_cap, net_dio, net_finish, net_in, net_jsat, net_opamp, net_rail, net_res, pick, popt, pot, taper_log

### run_first

`static __attribute__((noinline)) void run_first(float *x, int n)`  (line 245)

- **needs**: n samples
- **gives**: the first two circuits
- **touches**: x, S
- **fails**: as the solver in sdk/net.h
- calls: nothing of ours

### run_second

`static __attribute__((noinline)) void run_second(float *x, int n)`  (line 251)

- **needs**: n samples
- **gives**: the third circuit
- **touches**: x, S
- **fails**: as the solver in sdk/net.h
- calls: nothing of ours

### run

`static void run(float *x, int n)`  (line 257)

- **needs**: n samples at the frame's rate
- **gives**: the block through all three circuits, each at its rate
- **touches**: x, S
- **fails**: as the solver in sdk/net.h
- calls: clampf, down2, hp, run_first, run_second, up2

## effects/mid_drive/mid_drive.c

### popt

`INL void popt(float v, float lo, float hi, float scale, float *out)`  (line 58)

- **needs**: v a mod knob
- **gives**: at 0 the version's part stays, else the knob's value, held in its range
- **touches**: the number at out
- **fails**: never
- calls: clampf

### pick

`static int pick(float v, int hi, float dflt)`  (line 64)

- **needs**: nothing
- **gives**: which entry a switch knob names; at 0 the version's own
- **touches**: nothing
- **fails**: held within the list
- calls: clampf

### log2_up

`static float log2_up(float x)`  (line 70)

- **needs**: x above 0
- **gives**: an upper bound of log2(x), at most 1 too large
- **touches**: nothing
- **fails**: never for x above 0
- calls: nothing of ours

### follower_design

`static void follower_design(struct follower *q, float vcc, float rb, float rs, float g, float ro)`  (line 79)

- **needs**: the parts of an emitter follower
- **gives**: its numbers
- **touches**: q
- **fails**: never
- calls: clampf, log2_up

### tone_taper

`static float tone_taper(float k)`  (line 93)

- **needs**: nothing
- **gives**: the S shaped tone pot's way, 0 to 1
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf, dsp_exp2

### design

`static void design(const float *p, int full)`  (line 100)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: clampf, follower_design, log2_up, pick, popt, taper_log, tone_taper

### set_level

`static void set_level(const float *p)`  (line 184)

- **needs**: design()
- **gives**: the output pot with the load behind it
- **touches**: S.lev
- **fails**: held at the pot's ends
- calls: taper_log

### restart

`static void restart(const float *params)`  (line 190)

- **needs**: params the live knobs
- **gives**: see the function
- **touches**: S
- **fails**: never
- calls: design, set_level

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 202)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: see the function
- **touches**: all of its state
- **fails**: never
- calls: restart

### run_follower

`static __attribute__((noinline)) void run_follower(struct follower *q, float *state, float *x, int n)`  (line 209)

- **needs**: n samples
- **gives**: the input stage with its FET or transistor
- **touches**: x, its capacitors
- **fails**: never: solved without a loop, or two steps from a near guess
- calls: clampf, fexp2

### clip_loop

`static inline __attribute__((always_inline)) void clip_loop(float *x, int n, const int nd)`  (line 236)

- **needs**: nd how many diodes are fitted
- **gives**: the clipping stage solved for each sample
- **touches**: x, the loop's states in S
- **fails**: Newton stops at MAXIT with the best there is
- calls: clampf, ftanh

### run_clip

`static __attribute__((noinline)) void run_clip(float *x, int n)`  (line 300)

- **needs**: n samples
- **gives**: clip_loop() for the diodes fitted
- **touches**: x, S
- **fails**: as clip_loop()
- calls: clip_loop

### run_tone

`static __attribute__((noinline)) void run_tone(float *x, int n, float lev)`  (line 311)

- **needs**: n samples; lev the level at the block's start
- **gives**: tone stage and output, the level gliding
- **touches**: x, the loop's states in S
- **fails**: never
- calls: clampf

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 338)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; works for any n up to 64
- calls: clampf, design, down2, dsp_bits, restart, run_clip, run_follower, run_tone, set_level, up2

## effects/open_eq/open_eq.c

### clear_state

`static void clear_state(void)`  (line 35)

- **needs**: nothing
- **gives**: the filters are silent
- **touches**: S.z (Dyn EQ: also the follower)
- **fails**: never
- calls: nothing of ours

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 44)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: the five band equalizer from rest, at these knobs without a glide
- **touches**: all of its state
- **fails**: never
- calls: clear_state, dsp_peaking

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 55)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the five band equalizer; the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; n as given
- calls: clear_state, dsp_bits, dsp_peaking, dsp_tdf2_run

## effects/peq/peq.c

### clear_state

`static void clear_state(void)`  (line 48)

- **needs**: nothing
- **gives**: the filters are silent
- **touches**: S.z (Dyn EQ: also the follower)
- **fails**: never
- calls: nothing of ours

### clampf

`static float clampf(float x, float lo, float hi)`  (line 57)

- **needs**: lo not above hi
- **gives**: x held within lo and hi
- **touches**: nothing
- **fails**: not a number gives lo
- calls: nothing of ours

### update

`static void update(const float *params, int full)`  (line 64)

- **needs**: full 1: all
- **gives**: what hangs on knobs that moved is worked out anew
- **touches**: S.p and the filters
- **fails**: every knob is held within its range; nothing moved: nothing done
- calls: clampf, dsp_bits, dsp_peaking_cq

### level_of

`static float level_of(const float *params)`  (line 80)

- **needs**: params the live knobs
- **gives**: the Level knob as a factor
- **touches**: nothing
- **fails**: held within +-15 dB
- calls: clampf, dsp_exp2

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 90)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: the parametric equalizer from rest, at these knobs without a glide
- **touches**: all of its state
- **fails**: never
- calls: clear_state, level_of, update

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 101)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the parametric equalizer; the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; n as given
- calls: clear_state, dsp_tdf2_run, level_of, update

## effects/round_fuzz/round_fuzz.c

### popt

`INL void popt(float v, float lo, float hi, float scale, float *out)`  (line 87)

- **needs**: v a mod knob
- **gives**: at 0 the version's part stays, else the knob's value, held in its range
- **touches**: the number at out
- **fails**: never
- calls: clampf

### pot

`INL float pot(float r)`  (line 93)

- **needs**: r in kOhm, 0 or more
- **gives**: r, never below the wiper's own resistance
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### flog2

`INL float flog2(float x)`  (line 95)

- **needs**: x above 0
- **gives**: log2(x) within 0.01
- **touches**: nothing
- **fails**: wrong for 0 or less: not asked
- calls: dsp_bits, dsp_float

### maxf

`INL float maxf(float a, float b)`  (line 102)

- **needs**: nothing
- **gives**: the larger of the two, in one instruction
- **touches**: nothing
- **fails**: not a number loses
- calls: nothing of ours

### minf

`INL float minf(float a, float b)`  (line 112)

- **needs**: nothing
- **gives**: the smaller of the two, in one instruction
- **touches**: nothing
- **fails**: not a number loses
- calls: nothing of ours

### ex

`INL float ex(float a)`  (line 122)

- **needs**: nothing
- **gives**: 2 to the a
- **touches**: nothing
- **fails**: held from below at 2 to the -120
- calls: fexp2, maxf

### far_off

`static __attribute__((noinline)) float far_off(float u, float w, float a, float d)`  (line 126)

- **needs**: a step of Newton that goes far
- **gives**: a step in the logarithm instead, so the exponential cannot run away
- **touches**: nothing
- **fails**: never
- calls: flog2, maxf

### limit

`INL float limit(float u, float w, float a, float top)`  (line 135)

- **needs**: u the old, w the new voltage of a junction
- **gives**: w, held where the step was too far, not above top
- **touches**: nothing
- **fails**: never
- calls: far_off, minf

### still

`INL int still(float d, float x, float w, float la)`  (line 144)

- **needs**: a junction's step and place
- **gives**: 1 when it has settled or conducts nothing
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### next

`INL void next(int i, float w, const int line)`  (line 152)

- **needs**: i one of the junctions
- **gives**: a first guess for the next sample, on a line through the last two when line is 1
- **touches**: S.u[i], S.w[i]
- **fails**: never
- calls: maxf

### solve

`INL int solve(const lin *l, const float *restrict j, const float *restrict ib0, const float *restrict ic0, float *restrict v, const int pre, const int maxit)`  (line 161)

- **needs**: l the circuit's linear part, j its currents; S.u the first guess
- **gives**: the transistors' junctions balance with the circuit; how many steps it took
- **touches**: S.u, v
- **fails**: stops at maxit steps with the best there is; run() then deals with it
- calls: ex, limit, minf, next, still

### solve_slow

`static __attribute__((noinline)) int solve_slow(const lin *l, const float *j, const float *ib0, const float *ic0, float *v, int pre, int maxit)`  (line 258)

- **needs**: as solve()
- **gives**: the same, kept out of the quick path
- **touches**: S.u, v
- **fails**: as solve()
- calls: solve

### transistor

`static int transistor(bjt *q, float ge, float h, float leak)`  (line 260)

- **needs**: h the gain, leak in mA
- **gives**: the transistor's numbers
- **touches**: q
- **fails**: a leak below its least is held there
- calls: nothing of ours

### bias_point

`static __attribute__((noinline)) void bias_point(const int *ge, float vcc, float r1, float r23, float rf, float pf)`  (line 276)

- **needs**: the parts of the circuit
- **gives**: the voltages at rest, found by many small steps of the supply
- **touches**: S.u, S.ib0, S.ic0, S.w
- **fails**: never for the parts' ranges
- calls: ex, solve_slow

### clear

`static void clear(void)`  (line 320)

- **needs**: nothing
- **gives**: the filters between the two rates are silent
- **touches**: S.up, S.dn
- **fails**: never
- calls: nothing of ours

### design

`static void design(const float *p, int full)`  (line 327)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: bias_point, clampf, clear, popt, pot, taper_log, transistor

### restart

`static void restart(const float *params)`  (line 416)

- **needs**: params the live knobs
- **gives**: the two transistor fuzzes from rest
- **touches**: S
- **fails**: never
- calls: clear, design

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 424)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: the two transistor fuzzes from rest, at these knobs without a glide
- **touches**: all of its state
- **fails**: never
- calls: restart

### again

`static __attribute__((noinline)) int again(const float *j, float *v, int pre)`  (line 434)

- **needs**: a sample that solve() did not settle
- **gives**: the same sample solved from the state at rest, with more steps; how many it took, 0: settled
- **touches**: S.u, v
- **fails**: still not settled: run() keeps the sample before
- calls: solve_slow

### run

`INL void run(float *restrict x, int n, const int pre)`  (line 441)

- **needs**: n samples at the higher rate, volts
- **gives**: the circuit's output for them
- **touches**: x, the loop's states in S
- **fails**: a sample that does not settle is tried again from rest, then the last value stands
- calls: again, solve

### run_pair

`static __attribute__((noinline)) void run_pair(float *restrict x, int n)`  (line 501)

- **needs**: as run()
- **gives**: run() for the versions with two transistors
- **touches**: x, S
- **fails**: as run()
- calls: run

### run_three

`static __attribute__((noinline)) void run_three(float *restrict x, int n)`  (line 502)

- **needs**: as run()
- **gives**: run() for the version with three stages
- **touches**: x, S
- **fails**: as run()
- calls: run

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 504)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the two transistor fuzzes; the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; works for any n up to 64
- calls: clampf, design, down2, dsp_bits, restart, run_pair, run_three, up2

## effects/spring/spring.c

### look

`INL float look(const float *t, float lo, float inv, float x)`  (line 65)

- **needs**: t 65 numbers
- **gives**: the curve between two of them
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf

### zero

`static void zero(float *x, uint32_t n)`  (line 72)

- **needs**: n floats
- **gives**: all 0, without calling memset, which a module does not have
- **touches**: x
- **fails**: never
- calls: nothing of ours

### silence

`static void silence(void)`  (line 80)

- **needs**: nothing
- **gives**: springs and circuit are silent; knobs stay
- **touches**: T, S
- **fails**: never
- calls: zero

### lowpass

`static void lowpass(dsp_biquad *k, float hz, float q)`  (line 92)

- **needs**: hz below half the springs' rate
- **gives**: a second order low pass
- **touches**: k
- **fails**: never
- calls: dsp_sincos

### chain

`static int chain(float a[][2], float sec, float fc, float chirp)`  (line 104)

- **needs**: sec, fc, chirp above 0
- **gives**: the all-passes that make the echo's highs arrive as in that spring; how many
- **touches**: a
- **fails**: never more than NSEC
- calls: clampf, dsp_sincos, fsqrt

### loss

`static void loss(const float *p)`  (line 130)

- **needs**: springs()
- **gives**: what each spring loses on a pass
- **touches**: T
- **fails**: every knob is held within its range
- calls: clampf, dsp_exp2, dsp_sincos, fsqrt

### springs

`static void springs(const float *p)`  (line 146)

- **needs**: p the live knobs
- **gives**: length, corner and chirp of the tank's springs
- **touches**: T, S.nsp
- **fails**: every knob is held within its range
- calls: chain, clampf, lowpass

### circuit

`static void circuit(const float *p)`  (line 169)

- **needs**: p the live knobs
- **gives**: the tubes' and the mixer's numbers for the chosen unit
- **touches**: Q, R, the filters
- **fails**: every knob is held within its range
- calls: clampf, dsp_exp2

### design

`static void design(const float *p, int full)`  (line 194)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: circuit, dsp_bits, loss, springs

### drive

`static void drive(float *restrict x, int combo)`  (line 213)

- **needs**: volts at the input
- **gives**: the current in the driving coil
- **touches**: x, S
- **fails**: never
- calls: clampf, look

### passes

`static void passes(float *restrict s, const float *restrict a, int ns, float *restrict x)`  (line 237)

- **needs**: ns sections
- **gives**: 16 samples through the chain
- **touches**: x, s
- **fails**: never
- calls: nothing of ours

### ring

`static void ring(spring_t *t, const float *restrict in, float wob)`  (line 254)

- **needs**: 16 samples of the coil at in
- **gives**: one block of that spring, its end at W.v
- **touches**: t, W, S.seed
- **fails**: never
- calls: clampf, dsp_tdf2_run, passes

### net

`INL float net(float *restrict z, float vs, float vd)`  (line 284)

- **needs**: circuit()
- **gives**: the mixer pot's voltage in the 6G15
- **touches**: z
- **fails**: never
- calls: nothing of ours

### sane

`INL int sane(const float *x, int n, float lim)`  (line 292)

- **needs**: n floats
- **gives**: 1 when each is a number within +-lim
- **touches**: nothing
- **fails**: 0 otherwise: the caller starts anew
- calls: nothing of ours

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 300)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: the spring reverb from rest, at these knobs without a glide
- **touches**: all of its state
- **fails**: never
- calls: clampf, design, silence

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 311)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the spring reverb; the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it stops, or with Trail lets its echoes ring on; another n than 64 does nothing
- calls: clampf, design, down2, drive, net, ring, sane, silence, up2

## effects/stack/stack.c

### clear_state

`static void clear_state(void)`  (line 40)

- **needs**: nothing
- **gives**: the filters are silent
- **touches**: S.z (Dyn EQ: also the follower)
- **fails**: never
- calls: nothing of ours

### clampf

`static float clampf(float x, float lo, float hi)`  (line 49)

- **needs**: lo not above hi
- **gives**: x held within lo and hi
- **touches**: nothing
- **fails**: not a number gives lo
- calls: nothing of ours

### audio_taper

`static float audio_taper(float x)`  (line 56)

- **needs**: x 0 to 1
- **gives**: an audio pot's way, 0 to 1
- **touches**: nothing
- **fails**: never
- calls: dsp_exp2

### design

`static void design(const float *params)`  (line 61)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: audio_taper, clampf, dsp_finite

### update

`static void update(const float *params, int full)`  (line 105)

- **needs**: full 1: all
- **gives**: what hangs on knobs that moved is worked out anew
- **touches**: S.p and the filters
- **fails**: every knob is held within its range; nothing moved: nothing done
- calls: design, dsp_bits

### level_of

`static float level_of(const float *params)`  (line 118)

- **needs**: params the live knobs
- **gives**: the Level knob as a factor
- **touches**: nothing
- **fails**: held within +-15 dB
- calls: clampf, dsp_exp2

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 123)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: the tone stack from rest, at these knobs without a glide
- **touches**: all of its state
- **fails**: never
- calls: clear_state, level_of, update

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 131)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the tone stack; the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; n as given
- calls: clear_state, dsp_tdf2_run, level_of, update

## effects/sustainer/sustainer.c

### clampf

`static inline float clampf(float x, float lo, float hi)`  (line 94)

- **needs**: lo not above hi
- **gives**: x held within lo and hi
- **touches**: nothing
- **fails**: not a number gives lo
- calls: nothing of ours

### fexp2

`static inline __attribute__((always_inline)) float fexp2(float x)`  (line 102)

- **needs**: x from -126 to 127
- **gives**: 2 to the x within 0.01 %
- **touches**: nothing
- **fails**: wrong beyond: the solvers hold their values
- calls: dsp_bits, dsp_float

### solve

`static inline __attribute__((always_inline)) void solve(live *restrict q, float gie, float gel, const int diodes)`  (line 117)

- **needs**: q a stage's live numbers, gie and gel its currents
- **gives**: the stage's transistor and diodes balance
- **touches**: q->w, q->d, vb, vc
- **fails**: a fixed bound of steps
- calls: clampf, fexp2

### load_stage

`static inline __attribute__((always_inline)) live load_stage(const stage *q)`  (line 175)

- **needs**: nothing
- **gives**: a stage's numbers side by side for the loop
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### store_stage

`static inline __attribute__((always_inline)) void store_stage(stage *q, const live *l)`  (line 181)

- **needs**: nothing
- **gives**: the stage's memories put back
- **touches**: q
- **fails**: never
- calls: nothing of ours

### solve_dc

`static void solve_dc(stage *q, float gdc)`  (line 190)

- **needs**: gdc the load
- **gives**: the stage's voltages at rest, by halving 30 times
- **touches**: q
- **fails**: never
- calls: clampf, fexp2

### popt

`static int popt(float v, float *out)`  (line 214)

- **needs**: v a mod knob
- **gives**: 1 and its value; 0: the version's part stays
- **touches**: the number at out
- **fails**: never
- calls: nothing of ours

### taper

`static float taper(float k)`  (line 222)

- **needs**: nothing
- **gives**: an audio pot's way, 0 to 1
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf, dsp_exp2

### move_state

`static void move_state(float *s, float g0, float g1, float dv)`  (line 227)

- **needs**: g0, g1 the old and new part
- **gives**: a capacitor's charge kept while its part changes, so nothing clicks
- **touches**: s
- **fails**: never
- calls: nothing of ours

### set_volume

`static void set_volume(const float *p)`  (line 232)

- **needs**: p the live knobs
- **gives**: the volume pot as a factor
- **touches**: S.vol
- **fails**: held at the pot's ends
- calls: taper

### set_sustain

`static void set_sustain(const float *p)`  (line 238)

- **needs**: p the live knobs
- **gives**: the Sustain pot and what hangs on it
- **touches**: S.gtop, S.gbot, S.rs, S.gi2, S.i3, S.i4, S.q[1].gi
- **fails**: held at the pot's ends
- calls: clampf, taper

### q4

`static inline float q4(float vb4, int steps)`  (line 279)

- **needs**: steps 1 or more
- **gives**: the last transistor's collector voltage
- **touches**: S.w4, S.qx
- **fails**: a saturated one follows its line
- calls: clampf, fexp2

### design

`static void design(const float *p, int full)`  (line 300)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: clampf, fexp2, move_state, popt, q4, set_sustain, set_volume, solve_dc

### hb_paths

`static inline __attribute__((always_inline)) void hb_paths(float *restrict st, const float *restrict co, const int nc, float a, float b, float *restrict o0, float *restrict o1)`  (line 455)

- **needs**: nc pairs of numbers
- **gives**: a sample through both ways of the half band filter
- **touches**: st, o0, o1
- **fails**: never
- calls: nothing of ours

### up2

`static inline __attribute__((always_inline)) void up2(float *restrict st, const float *co, const int nc, float *x, int n)`  (line 473)

- **needs**: room for 2 n at x
- **gives**: n samples at twice the rate
- **touches**: x, st
- **fails**: never
- calls: hb_paths

### down2

`static inline __attribute__((always_inline)) void down2(float *restrict st, const float *co, const int nc, float *x, int n)`  (line 481)

- **needs**: 2 n samples at x
- **gives**: n samples at half the rate
- **touches**: x, st
- **fails**: never
- calls: hb_paths

### clear_filters

`static void clear_filters(void)`  (line 491)

- **needs**: nothing
- **gives**: the filters are silent
- **touches**: S.up, S.dn, S.i4c, S.i7c, S.hp_x, S.hp_y
- **fails**: never
- calls: nothing of ours

### restart

`static void restart(const float *params)`  (line 500)

- **needs**: params the live knobs
- **gives**: see the function
- **touches**: S
- **fails**: never
- calls: clear_filters, design

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 508)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: see the function
- **touches**: all of its state
- **fails**: never
- calls: restart

### run_booster

`static __attribute__((noinline)) void run_booster(float *x, int n)`  (line 515)

- **needs**: n samples
- **gives**: the first transistor stage
- **touches**: x, S.q[0], its capacitors
- **fails**: as solve()
- calls: load_stage, solve, store_stage

### run_clip2

`static inline __attribute__((always_inline)) void run_clip2(float *x, int n, const int diodes)`  (line 549)

- **needs**: diodes 0 or 1
- **gives**: the first clipping stage
- **touches**: x, S.q[1], its capacitors
- **fails**: as solve()
- calls: load_stage, solve, store_stage

### run_clip3

`static inline __attribute__((always_inline)) void run_clip3(float *x, int n, const int diodes, const int bypass)`  (line 579)

- **needs**: diodes, bypass 0 or 1
- **gives**: the second clipping stage and the tone part
- **touches**: x, S.q[2], its capacitors
- **fails**: as solve()
- calls: load_stage, solve, store_stage

### run_clippers

`static void run_clippers(float *x, int n)`  (line 619)

- **needs**: n samples
- **gives**: both clipping stages, the tone part and the last transistor, by what is fitted
- **touches**: x, S
- **fails**: as solve()
- calls: q4, run_clip2, run_clip3

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 642)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; works for any n up to 64
- calls: clampf, design, down2, dsp_bits, restart, run_booster, run_clippers, set_sustain, set_volume, up2

## effects/three_heads/three_heads.c

### seconds

`static float seconds(const float *p, uint32_t beat)`  (line 64)

- **needs**: beat in ms
- **gives**: the delay in seconds from knob or note
- **touches**: nothing
- **fails**: held within 0.02 and 4; long notes are halved
- calls: clampf

### heads_of

`static int heads_of(const float *p)`  (line 75)

- **needs**: nothing
- **gives**: which heads play, a bit each
- **touches**: nothing
- **fails**: held within the seven positions
- calls: clampf

### last_of

`INL int last_of(int m)`  (line 76)

- **needs**: m heads as bits
- **gives**: the last head that plays
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### knob

`static float knob(const float *p, int i)`  (line 78)

- **needs**: i one of K_*
- **gives**: a part's value from its knob
- **touches**: nothing
- **fails**: held within its range
- calls: clampf, dsp_exp2

### gauss

`static void gauss(float a[][10], int n)`  (line 94)

- **needs**: n equations, their matrix not singular
- **gives**: the matrix solved, its right sides replaced by the answers
- **touches**: a
- **fails**: never for real parts
- calls: nothing of ours

### blank

`static void blank(float a[][10], int n)`  (line 109)

- **needs**: n rows
- **gives**: a matrix of zeros
- **touches**: a
- **fails**: never
- calls: nothing of ours

### res

`static void res(float a[][10], int p, int q, float g)`  (line 116)

- **needs**: p, q nodes
- **gives**: a conductance between them, q below 0: to ground
- **touches**: a
- **fails**: never
- calls: nothing of ours

### cap

`static float cap(float a[][10], int p, int q, int col, float g, float r)`  (line 123)

- **needs**: g = 2 C fs, r in series
- **gives**: a capacitor as a resistor and its memory in column col; the resistor's share
- **touches**: a
- **fails**: never
- calls: res

### mixer

`static void mixer(void)`  (line 133)

- **needs**: S.k
- **gives**: the mixer's network with its two capacitors, solved
- **touches**: S.mx, S.m.jm, S.s.jm, S.g56
- **fails**: never for real parts
- calls: blank, cap, gauss, res

### tone

`static void tone(void)`  (line 158)

- **needs**: S.k
- **gives**: the tone controls' network, solved
- **touches**: S.tn
- **fails**: never for real parts
- calls: blank, cap, gauss, res

### wipe

`static void wipe(const float *p, uint32_t beat)`  (line 182)

- **needs**: p the live knobs, beat in ms
- **gives**: blank tape, running at speed as if it had never stood still
- **touches**: S, pos
- **fails**: never
- calls: heads_of, last_of, seconds

### rnd

`static float rnd(void)`  (line 204)

- **needs**: nothing
- **gives**: the next number by chance, -1 to 1
- **touches**: S.seed
- **fails**: never
- calls: nothing of ours

### wave

`INL float wave(uint32_t ph)`  (line 210)

- **needs**: nothing
- **gives**: a sine from two parabolas, -1 to 1
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### run

`static float run(const float *p, uint32_t beat, int last)`  (line 217)

- **needs**: once a block; last the last head
- **gives**: the tape has moved on, motor and wow included; how strong the drop outs are
- **touches**: S.per, S.x, S.blk, pos, S.r1 to r3
- **fails**: a speed that makes no sense is replaced
- calls: clampf, rnd, seconds, wave

### head

`static void head(int h, float *restrict o, float g, int play)`  (line 236)

- **needs**: h below 3; play 0: only follow
- **gives**: 64 samples from that head, g times, added
- **touches**: o, S.h[h]
- **fails**: silence where the tape is still blank
- calls: clampf

### biq

`static void biq(const float *restrict c, float *restrict z, float *restrict x)`  (line 275)

- **needs**: c five numbers
- **gives**: 64 samples through a filter
- **touches**: x, z
- **fails**: never
- calls: nothing of ours

### row

`static void row(const float t[][5], float at, float *restrict c)`  (line 288)

- **needs**: t 17 rows, at 0 to 16
- **gives**: the filter between two rows
- **touches**: c
- **fails**: held at the last row
- calls: nothing of ours

### playback

`static void playback(chain_t *restrict c, float *restrict x, float *restrict rec, const float *restrict l1, const float *restrict l2, float echo, float decho)`  (line 298)

- **needs**: the tape's 64 samples at x
- **gives**: playback amplifier, tone and mixer; what goes back to the tape at rec
- **touches**: x, rec, c
- **fails**: never
- calls: biq, dsp_exp2

### record

`static void record(const float *restrict x, float drop)`  (line 333)

- **needs**: 64 samples of node 12
- **gives**: they are on the tape, squeezed as by the amplifier and the tape
- **touches**: tape, S
- **fails**: never
- calls: clampf, down2, up2

### sane

`static int sane(const float *x, uint32_t n, float lim)`  (line 357)

- **needs**: n floats
- **gives**: 1 when each is a number within +-lim
- **touches**: nothing
- **fails**: 0 otherwise: the caller starts anew
- calls: nothing of ours

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 365)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word: the length of a beat in ms
- **gives**: see the function
- **touches**: all of its state
- **fails**: never
- calls: knob, mixer, tone, wipe

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)`  (line 378)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs, beat the length of a beat in ms; ctl() before
- **gives**: the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it stops, or with Trail lets its echoes ring on; another n than 64 does nothing
- calls: clampf, head, heads_of, knob, last_of, mixer, playback, record, rnd, row, run, sane, tone, wipe

## effects/tilt/tilt.c

### clear_state

`static void clear_state(void)`  (line 31)

- **needs**: nothing
- **gives**: the filters are silent
- **touches**: S.z (Dyn EQ: also the follower)
- **fails**: never
- calls: nothing of ours

### clampf

`static float clampf(float x, float lo, float hi)`  (line 40)

- **needs**: lo not above hi
- **gives**: x held within lo and hi
- **touches**: nothing
- **fails**: not a number gives lo
- calls: nothing of ours

### update

`static void update(const float *params, int full)`  (line 47)

- **needs**: full 1: all
- **gives**: what hangs on knobs that moved is worked out anew
- **touches**: S.p and the filters
- **fails**: every knob is held within its range; nothing moved: nothing done
- calls: clampf, dsp_bits, dsp_shelf

### level_of

`static float level_of(const float *params)`  (line 59)

- **needs**: params the live knobs
- **gives**: the Level knob as a factor
- **touches**: nothing
- **fails**: held within +-15 dB
- calls: clampf, dsp_exp2

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 64)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: the tilt equalizer from rest, at these knobs without a glide
- **touches**: all of its state
- **fails**: never
- calls: clear_state, level_of, update

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 72)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the block played through the tilt equalizer; the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; n as given
- calls: clear_state, dsp_tdf2_run, level_of, update

## effects/touch_amp/touch_amp.c

### popt

`INL void popt(float v, float lo, float hi, float scale, float *out)`  (line 69)

- **needs**: v a mod knob
- **gives**: at 0 the version's part stays, else the knob's value, held in its range
- **touches**: the number at out
- **fails**: never
- calls: clampf

### pick

`static int pick(float v, int hi, float dflt)`  (line 75)

- **needs**: nothing
- **gives**: which entry a switch knob names; at 0 the version's own
- **touches**: nothing
- **fails**: held within the list
- calls: clampf

### log2_up

`static float log2_up(float x)`  (line 81)

- **needs**: x above 0
- **gives**: an upper bound of log2(x), at most 1 too large
- **touches**: nothing
- **fails**: never for x above 0
- calls: nothing of ours

### pot

`INL float pot(float r)`  (line 89)

- **needs**: r in kOhm, 0 or more
- **gives**: r, never below the wiper's own resistance
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### jfet

`INL float jfet(float a0, float b0, float rs, float rd, float aq)`  (line 93)

- **needs**: the transistor's voltages and the resistors around it
- **gives**: its current, both regions, without a loop
- **touches**: nothing
- **fails**: 0 when cut off
- calls: fsqrt

### design

`static void design(const float *p, int full)`  (line 108)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: clampf, dsp_bits, jfet, log2_up, pick, popt, pot, taper_log

### restart

`static void restart(const float *params)`  (line 236)

- **needs**: params the live knobs
- **gives**: see the function
- **touches**: S
- **fails**: never
- calls: design

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 247)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs, word is not used
- **gives**: see the function
- **touches**: all of its state
- **fails**: never
- calls: restart

### flog2

`INL float flog2(float x)`  (line 253)

- **needs**: x above 0
- **gives**: log2(x) within 0.01
- **touches**: nothing
- **fails**: wrong for 0 or less: not asked
- calls: dsp_bits, dsp_float

### log_step

`static __attribute__((noinline)) float log_step(float o, float dd, float e, float al, float be, float ep, float en, float dkp, float dkn)`  (line 262)

- **needs**: o the diodes' last voltage, dd Newton's step
- **gives**: a step that cannot overshoot: in the logarithm while a diode conducts
- **touches**: nothing
- **fails**: never
- calls: flog2

### tanh_small

`INL float tanh_small(float u)`  (line 279)

- **needs**: nothing
- **gives**: tanh(u), quickly where it is small
- **touches**: nothing
- **fails**: never
- calls: ftanh

### run_gain

`static __attribute__((noinline)) void run_gain(float *x, int n)`  (line 286)

- **needs**: n samples
- **gives**: the gain stage: op-amp with its speed and its limits
- **touches**: x, the loop's states in S
- **fails**: never
- calls: clampf, tanh_small

### clip_loop

`static inline __attribute__((always_inline)) void clip_loop(float *x, int n, const int nd)`  (line 327)

- **needs**: nd how many diodes are fitted
- **gives**: the clipping stage solved for each sample
- **touches**: x, the loop's states in S
- **fails**: Newton stops at MAXIT with the best there is
- calls: clampf, log_step, tanh_small

### run_clip

`static __attribute__((noinline)) void run_clip(float *x, int n)`  (line 405)

- **needs**: n samples
- **gives**: clip_loop() for the diodes fitted
- **touches**: x, S
- **fails**: as clip_loop()
- calls: clip_loop

### run_tone

`static __attribute__((noinline)) void run_tone(float *x, int n, float lev)`  (line 416)

- **needs**: n samples; lev the level at the block's start
- **gives**: tone stage and output, the level gliding
- **touches**: x, the loop's states in S
- **fails**: never
- calls: clampf, fexp2

### run_jfet

`static __attribute__((noinline)) void run_jfet(float *x, int n, float lev)`  (line 454)

- **needs**: n samples
- **gives**: the output transistor
- **touches**: x, its capacitors
- **fails**: never: solved without a loop
- calls: jfet

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 472)

- **needs**: the audio interrupt; buf n (64) frames in pairs, params the 15 live knobs; ctl() before
- **gives**: the filters or parts of a knob that moved are worked out anew
- **touches**: buf, S
- **fails**: a state that is no number or far too large starts anew; switched off it does nothing; its state stays; works for any n up to 64
- calls: clampf, design, down2, dsp_bits, restart, run_clip, run_gain, run_jfet, run_tone, up2

## effects/treble_up/treble_up.c

### design

`static void design(const float *p, int full)`  (line 31)

- **needs**: p the live knobs, full 1: all from rest
- **gives**: the circuit's numbers from its parts; charges are kept when a knob moves
- **touches**: S
- **fails**: every knob is held within its range
- calls: clear, cmax, pick, popt, pot, taper_log

### run

`static __attribute__((noinline)) void run(float *x, int n)`  (line 83)

- **needs**: n samples
- **gives**: the circuit's output
- **touches**: x, S.c
- **fails**: as the solver in sdk/circuit.h
- calls: nothing of ours

## effects/fx/a2.h

### a2_taps

`static __attribute__((noinline)) void a2_taps(const float *w, const float *restrict x1, const float *restrict x2, float *restrict y, int n)`  (line 22)

- **needs**: n even or a pair more room; two taps of a layer
- **gives**: their share added
- **touches**: y
- **fails**: never
- calls: nothing of ours

### a2_first

`static __attribute__((noinline)) void a2_first(const float *w, const float *restrict in, float *restrict y, int n)`  (line 45)

- **needs**: as a2_taps()
- **gives**: the layer's start: bias and input
- **touches**: y
- **fails**: never
- calls: nothing of ours

### a2_next

`static __attribute__((noinline)) void a2_next(const float *l, const float *restrict z, float *restrict sum, const float *restrict u, float *restrict v, int n)`  (line 59)

- **needs**: the layer's sums at z
- **gives**: the activation, the head's share and the next layer's input
- **touches**: sum, v
- **fails**: never
- calls: nothing of ours

### a2_dot

`static __attribute__((noinline)) float a2_dot(const float *restrict w, const float *restrict x, int n)`  (line 88)

- **needs**: n a multiple of 12
- **gives**: the sum of the products
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### a2_pair

`static __attribute__((noinline)) float a2_pair(const float *restrict w, const float *restrict x, float p)`  (line 108)

- **needs**: RT samples at x, p 0 to 1
- **gives**: two filters' sums, mixed by p
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### a2_between

`INL float a2_between(const float *x, float t)`  (line 130)

- **needs**: a2_start(); t 0 to 1
- **gives**: the sound between two samples
- **touches**: nothing
- **fails**: never
- calls: a2_pair

### a2_quiet

`static __attribute__((noinline)) void a2_quiet(void)`  (line 138)

- **needs**: a2_bind()
- **gives**: every layer holds what silence would have left, so nothing thumps
- **touches**: A2
- **fails**: never
- calls: a2_dot, a2_first, a2_next, a2_taps, zero

### a2_start

`static __attribute__((noinline)) void a2_start(void)`  (line 167)

- **needs**: once when the module is loaded
- **gives**: the filters between 44.1 and 48 kHz
- **touches**: A2.fir
- **fails**: never
- calls: dsp_sincos, fsqrt

### a2_bind

`static __attribute__((noinline)) void a2_bind(const a2_t *q)`  (line 190)

- **needs**: q a whole capture (whole())
- **gives**: its weights in the order they are needed, its lines and fast memory shared out
- **touches**: A2
- **fails**: never: the sizes are the same for every A2
- calls: a2_quick, a2_quiet

### a2_run

`static void a2_run(const a2_t *q, const float *restrict x, float *restrict y)`  (line 236)

- **needs**: a2_bind(); x 64 samples
- **gives**: the capture's 64 samples, through 48 kHz and back
- **touches**: y, A2
- **fails**: never
- calls: a2_between, a2_dot, a2_first, a2_next, a2_taps, zero

## effects/fx/capture.h

### sum_of

`static uint32_t sum_of(const cap_t *c)`  (line 31)

- **needs**: c->size is one of the two kinds'
- **gives**: the sum over everything behind the head
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### whole

`static int whole(const cap_t *c)`  (line 39)

- **needs**: nothing
- **gives**: 1 when c is a whole capture of ours
- **touches**: nothing
- **fails**: 0 otherwise: it is not played
- calls: sum_of

### fetch

`static void fetch(void)`  (line 41)

- **needs**: the main loop, at ctl()
- **gives**: the ten places' captures in fast memory, only those that changed read anew
- **touches**: mine
- **fails**: a place that is no capture counts as empty
- calls: whole, zero

### A2OF

`static const a2_t *A2OF(int v)`  (line 67)

- **needs**: fetch()
- **gives**: the A2 capture of voice v
- **touches**: nothing
- **fails**: 0 when it is none
- calls: nothing of ours

### NET

`static const net_t *NET(int v)`  (line 68)

- **needs**: fetch()
- **gives**: the network of voice v
- **touches**: nothing
- **fails**: one that lets the guitar through dry when there is none
- calls: A2OF

## effects/fx/half.h

### half_

`INL float half_(const float *restrict a, float *restrict z, float x)`  (line 5)

- **needs**: a with room for a[2]; z three numbers
- **gives**: a sample through two all-passes
- **touches**: the memory at z
- **fails**: never
- calls: nothing of ours

## effects/fx/lamp.h

### dual_lamp

`INL float dual_lamp(float v)`  (line 8)

- **needs**: v volts at the lamp's driver
- **gives**: log2 of the frequency where the stages stand, by the photocell's data sheet
- **touches**: nothing
- **fails**: held within 0 and 0.8 V
- calls: dsp_exp2, flog2

### dual_feed

`INL float dual_feed(float f, float rs)`  (line 16)

- **needs**: f 0 to 1
- **gives**: the feedback pot's gain
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

## effects/fx/vactrol.h

### vac_step

`INL float vac_step(float l, float i, int four, float dt)`  (line 6)

- **needs**: l the light taken up, i the lamp's current, dt seconds
- **gives**: the light one step on
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### vac_k

`INL float vac_k(float l, int four)`  (line 11)

- **needs**: l 0 or more
- **gives**: the cell's resistance in kOhm
- **touches**: nothing
- **fails**: never
- calls: dsp_exp2, flog2

## effects/sdk/circuit.h

### cmax

`INL float cmax(float a, float b)`  (line 40)

- **needs**: nothing
- **gives**: the larger; the number when one is none
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### cexp2

`INL float cexp2(float a)`  (line 50)

- **needs**: a below 126
- **gives**: 2 to the power a, from -120 on
- **touches**: nothing
- **fails**: as fexp2()
- calls: cmax, fexp2

### clog2

`INL float clog2(float x)`  (line 52)

- **needs**: x above 0
- **gives**: log to the base 2 within 0.01
- **touches**: nothing
- **fails**: no meaning for 0 or less
- calls: dsp_bits, dsp_float

### clog2d

`static double clog2d(double x)`  (line 59)

- **needs**: x above 0
- **gives**: the same in double, to a float's accuracy
- **touches**: nothing
- **fails**: does not end for 0 or less
- calls: nothing of ours

### climit

`INL float climit(float u, float w, float a, float k)`  (line 71)

- **needs**: u where the junction is, w where Newton wants it, a its exponent at u, k its slope
- **gives**: w, or less far when that would shoot up the exponential
- **touches**: nothing
- **fails**: never
- calls: clog2, cmax

### CF_begin

`static void CF_(begin)(CF_(t) *restrict c, double gt, int nn)`  (line 97)

- **needs**: room at c
- **gives**: an empty netlist of nn nodes, gt twice the sampling rate per ms
- **touches**: c
- **fails**: never
- calls: nothing of ours

### CF_st

`static void CF_(st)(double (*G)[CN], int a, int b, double g)`  (line 110)

- **needs**: nodes a, b, 0 the ground
- **gives**: the conductance g between them is counted in
- **touches**: the matrix G
- **fails**: never
- calls: nothing of ours

### CF_res

`__attribute__((unused)) static void CF_(res)(CF_(t) *c, int a, int b, float r)`  (line 120)

- **needs**: CF_begin()
- **gives**: a resistor in kOhm
- **touches**: c
- **fails**: 0 or less: no such part
- calls: nothing of ours

### CF_rail

`__attribute__((unused)) static void CF_(rail)(CF_(t) *c, int a, float v, float r)`  (line 126)

- **needs**: a not the ground
- **gives**: a resistor to a supply of v volts
- **touches**: c
- **fails**: 0 or less: no such part
- calls: nothing of ours

### CF_in

`__attribute__((unused)) static void CF_(in)(CF_(t) *c, int a, float gain, float r)`  (line 134)

- **needs**: a not the ground, r above 0
- **gives**: the sound comes in at a, gain times, behind r
- **touches**: c
- **fails**: divides by zero for r 0
- calls: nothing of ours

### CF_cap

`__attribute__((unused)) static void CF_(cap)(CF_(t) *c, int k, int a, int b, float v)`  (line 140)

- **needs**: k below the circuit's number of states, v in uF
- **gives**: capacitor number k
- **touches**: c
- **fails**: not checked: the numbers are constants of the module
- calls: nothing of ours

### CF_ind

`__attribute__((unused)) static void CF_(ind)(CF_(t) *c, int k, int a, int b, float v)`  (line 148)

- **needs**: k as above, v above 0 in kH
- **gives**: coil number k
- **touches**: c
- **fails**: divides by zero for v 0
- calls: nothing of ours

### CF_port

`static void CF_(port)(CF_(t) *c, int k, int a, int b, double is, float slope)`  (line 156)

- **needs**: k below the circuit's number of ports
- **gives**: a place for a curved part
- **touches**: c
- **fails**: not checked: constants of the module
- calls: nothing of ours

### CF_put

`INL void CF_(put)(CF_(t) *c, int a, int k, double v)`  (line 164)

- **needs**: k a port
- **gives**: its current goes into node a, v times
- **touches**: c
- **fails**: nothing for the ground
- calls: nothing of ours

### CF_bjt

`__attribute__((unused)) static void CF_(bjt)(CF_(t) *c, int k, int cc, int b, int e, float is, float bf, float br)`  (line 171)

- **needs**: ports k, k + 1 free; bf, br above 0
- **gives**: an NPN transistor with both junctions
- **touches**: c
- **fails**: as CF_port()
- calls: nothing of ours

### CF_dio

`__attribute__((unused)) static void CF_(dio)(CF_(t) *c, int k, int a, int b, float is, float n)`  (line 184)

- **needs**: port k free, its kind CJ or CA
- **gives**: a diode, or a pair back to back
- **touches**: c
- **fails**: as CF_port()
- calls: nothing of ours

### CF_jfet

`__attribute__((unused)) static void CF_(jfet)(CF_(t) *c, int k, int d, int g, int s, float beta, float vto)`  (line 192)

- **needs**: ports k, k + 1 free
- **gives**: an N channel field effect transistor in both regions
- **touches**: c
- **fails**: as CF_port()
- calls: nothing of ours

### CF_opamp

`__attribute__((unused)) static void CF_(opamp)(CF_(t) *c, int p, int m, int o)`  (line 203)

- **needs**: a node free, o to be driven
- **gives**: an ideal op-amp
- **touches**: c: one node more
- **fails**: without feedback in the circuit the result is 0
- calls: nothing of ours

### CF_gauss

`static void CF_(gauss)(CF_(t) *restrict c, int nr)`  (line 212)

- **needs**: c->lu, c->rh hold the equations
- **gives**: c->rh holds the solutions
- **touches**: c->lu, c->rh
- **fails**: a node nothing holds gets 0 instead of infinity
- calls: nothing of ours

### CF_at

`INL double CF_(at)(const CF_(t) *c, int a, int b, int k)`  (line 251)

- **needs**: after CF_gauss()
- **gives**: the voltage between a and b for right-hand side k
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### CF_newton

`INL int CF_(newton)(CF_(t) *restrict c, const float *restrict p, float *restrict v, float *restrict fo, const float (*restrict K)[CP], const int maxit)`  (line 257)

- **needs**: the ports as CF_finish() left them; p the open voltages
- **gives**: the ports' voltages v and currents fo, a guess for the next sample; how many steps it took
- **touches**: c, v, fo
- **fails**: after maxit steps the best estimate
- calls: cexp2, clampf, climit, cmax

### CF_offset

`static void CF_(offset)(CF_(t) *restrict c, const double *vb)`  (line 353)

- **needs**: the voltages at rest
- **gives**: the ports' exponents and currents there
- **touches**: c
- **fails**: never
- calls: cexp2, clog2d, cmax

### CF_rest

`static __attribute__((noinline)) void CF_(rest)(CF_(t) *restrict c)`  (line 372)

- **needs**: a whole netlist, K0 and e0 worked out
- **gives**: the working point without sound
- **touches**: c
- **fails**: after five times 60 steps the best estimate
- calls: nothing of ours

### CF_finish

`static __attribute__((noinline)) void CF_(finish)(CF_(t) *restrict c, int out, float gain, int full)`  (line 397)

- **needs**: a whole netlist
- **gives**: the circuit is ready to play; working point and matrices
- **touches**: c
- **fails**: see CF_rest()
- calls: nothing of ours

### CF_step

`INL float CF_(step)(CF_(t) *restrict c, float in)`  (line 467)

- **needs**: CF_finish(); the audio interrupt
- **gives**: the next output sample
- **touches**: c's states
- **fails**: a sample without a solution goes on from the best estimate; a sound that ran away is caught by the effect's proc()
- calls: nothing of ours

## effects/sdk/conv.h

### cv_turn

`static void cv_turn(float w, float *p)`  (line 36)

- **needs**: w between -pi and pi
- **gives**: its cosine and sine
- **touches**: the two numbers at p
- **fails**: loses accuracy outside
- calls: dsp_sincos

### conv_init

`static void conv_init(void)`  (line 42)

- **needs**: once before anything else of conv.h
- **gives**: the factors all transforms use
- **touches**: cv8, cv4
- **fails**: never
- calls: cv_turn

### conv64_in

`static __attribute__((noinline)) void conv64_in(const float *restrict x0, const float *restrict x1, float *restrict X, int step)`  (line 53)

- **needs**: conv_init(); 64 samples each at x0 (before) and x1 (now)
- **gives**: their transform, 64 complex numbers, pairs of bins step apart
- **touches**: X
- **fails**: never
- calls: nothing of ours

### conv64_out

`static __attribute__((noinline)) void conv64_out(const float *restrict Y, float *restrict y)`  (line 85)

- **needs**: conv_init(); 64 complex numbers at Y
- **gives**: the 64 new samples
- **touches**: y
- **fails**: never
- calls: nothing of ours

### conv16_in

`static __attribute__((noinline)) void conv16_in(const float *restrict x0, const float *restrict x1, float *restrict X, int step)`  (line 108)

- **needs**: as conv64_in() for 16
- **gives**: the same for 16
- **touches**: X
- **fails**: never
- calls: nothing of ours

### conv16_out

`static __attribute__((noinline)) void conv16_out(const float *restrict Y, float *restrict y)`  (line 130)

- **needs**: as conv64_out() for 16
- **gives**: the same for 16
- **touches**: y
- **fails**: never
- calls: nothing of ours

### conv_ir

`static __attribute__((noinline)) void conv_ir(const float *h, int B, int P, float *H)`  (line 152)

- **needs**: conv_init(); P * B taps at h, B 64 or 16
- **gives**: the filter's parts, transformed, the scale taken in
- **touches**: H
- **fails**: never; takes long: for a start or a change of filter
- calls: zero

### conv_mac

`static __attribute__((noinline)) void conv_mac(const float *restrict X, int xs, const float *restrict H, int P, float *restrict Y, int pairs)`  (line 163)

- **needs**: P even, both above 0
- **gives**: for each pair of bins the sum over all parts
- **touches**: Y
- **fails**: P or pairs 0 would not end on the pedal
- calls: nothing of ours

## effects/sdk/drive.h

### clampf

`INL float clampf(float x, float lo, float hi)`  (line 15)

- **needs**: lo not above hi
- **gives**: x held between them
- **touches**: nothing
- **fails**: lo for no number: this is where a broken input ends
- calls: nothing of ours

### fsqrt

`INL float fsqrt(float x)`  (line 26)

- **needs**: x 0 or more
- **gives**: its square root
- **touches**: nothing
- **fails**: no number for less than 0
- calls: nothing of ours

### fexp2

`INL float fexp2(float x)`  (line 37)

- **needs**: x within -126 to 126; NOT checked
- **gives**: 2 to the power x, wrong by less than 8e-5 of it
- **touches**: nothing
- **fails**: nonsense outside: callers hold x
- calls: dsp_bits, dsp_float

### ftanh

`INL float ftanh(float x)`  (line 46)

- **needs**: nothing
- **gives**: tanh, wrong by less than 1.3e-4, exactly 1 beyond 5
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### taper_log

`INL float taper_log(float k)`  (line 56)

- **needs**: nothing
- **gives**: 0 to 1 for k 0 to 100, a tenth at half: a volume pot's way
- **touches**: nothing
- **fails**: k is held within 0 to 100
- calls: clampf, dsp_exp2

### hb_paths

`INL void hb_paths(float *restrict st, const float *restrict co, const int nc, float a, float b, float *restrict o0, float *restrict o1)`  (line 62)

- **needs**: st holds 2 nc + 2 numbers
- **gives**: one step of the two chains of a half-band filter
- **touches**: st, the numbers at o0, o1
- **fails**: never
- calls: nothing of ours

### up2

`INL void up2(float *restrict st, const float *co, const int nc, float *x, int n)`  (line 80)

- **needs**: x has room for 2 n; st as hb_paths()
- **gives**: the n samples at twice the rate, in place
- **touches**: x, st
- **fails**: never
- calls: hb_paths

### down2

`INL void down2(float *restrict st, const float *co, const int nc, float *x, int n)`  (line 88)

- **needs**: x holds 2 n samples
- **gives**: every second one, those above half the rate taken out first, in place
- **touches**: x, st
- **fails**: never
- calls: hb_paths

## effects/sdk/dsp.h

### dsp_bits

`static inline uint32_t dsp_bits(float x)`  (line 18)

- **needs**: nothing
- **gives**: the 32 bits of the float
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### dsp_float

`static inline float dsp_float(uint32_t u)`  (line 19)

- **needs**: nothing
- **gives**: the float with these bits
- **touches**: nothing
- **fails**: any bits are taken, those of no number too
- calls: nothing of ours

### dsp_finite

`static inline int dsp_finite(float x)`  (line 20)

- **needs**: nothing
- **gives**: 1 for a number, 0 for infinity and no number
- **touches**: nothing
- **fails**: never
- calls: dsp_bits

### dsp_exp2

`static inline float dsp_exp2(float x)`  (line 23)

- **needs**: nothing
- **gives**: 2 to the power x, wrong by some 1e-7 of it
- **touches**: nothing
- **fails**: 0 below -126, held at 127; no meaning for no number
- calls: dsp_float

### dsp_db_to_A

`static inline float dsp_db_to_A(float db)`  (line 41)

- **needs**: db the gain of a bell or shelf
- **gives**: the A of the usual formulas, 10 to the power db / 40
- **touches**: nothing
- **fails**: as dsp_exp2()
- calls: dsp_exp2

### dsp_sincos

`static inline void dsp_sincos(float w, float *s, float *c)`  (line 44)

- **needs**: w 0 to pi
- **gives**: sine and cosine, wrong by less than 1e-8 before rounding
- **touches**: the numbers at s and c
- **fails**: loses accuracy outside
- calls: nothing of ours

### dsp_peaking

`static inline void dsp_peaking(dsp_biquad *k, float f0, float q, float db, float fs)`  (line 67)

- **needs**: f0 below fs / 2, q above 0
- **gives**: a bell filter at k, ready to run
- **touches**: the filter at k
- **fails**: no meaning outside those ranges
- calls: dsp_db_to_A, dsp_sincos

### dsp_tdf2_run

`static inline float dsp_tdf2_run(const dsp_biquad *k, dsp_tdf2 *z, float x)`  (line 81)

- **needs**: a stable filter at k, its memory at z
- **gives**: the filtered sample
- **touches**: the memory at z
- **fails**: a number that is none stays in the memory: the caller looks for it
- calls: nothing of ours

## effects/sdk/eq.h

### dsp_log2

`static inline float dsp_log2(float x)`  (line 17)

- **needs**: nothing
- **gives**: log to the base 2, wrong by less than 3e-9 before rounding
- **touches**: nothing
- **fails**: -126 for 0, less, too small or no number
- calls: dsp_bits, dsp_float

### eq_tan_half

`static inline float eq_tan_half(float f, float fs)`  (line 37)

- **needs**: f 0 to below fs / 2
- **gives**: tan(pi f / fs)
- **touches**: nothing
- **fails**: grows without end near fs / 2
- calls: dsp_sincos

### dsp_peaking_cq

`static inline void dsp_peaking_cq(dsp_biquad *k, float f0, float q, float db, float fs)`  (line 47)

- **needs**: as dsp_peaking()
- **gives**: a bell whose width does not change with its gain, cut and boost mirror images
- **touches**: the filter at k
- **fails**: as dsp_peaking()
- calls: dsp_db_to_A, dsp_peaking

### dsp_shelf

`static inline void dsp_shelf(dsp_biquad *k, float f0, float db, float fs, int high)`  (line 56)

- **needs**: f0 below fs / 2; high 0 or 1
- **gives**: a low or high shelf with half its decibels at f0
- **touches**: the filter at k
- **fails**: as dsp_peaking()
- calls: dsp_db_to_A, dsp_exp2, dsp_sincos

### eq_peak_db

`static inline float eq_peak_db(float om, float q, float A)`  (line 89)

- **needs**: om a frequency over the bell's own (as tangents), q above 0, A from dsp_db_to_A()
- **gives**: the bell's gain there in dB
- **touches**: nothing
- **fails**: never within those ranges
- calls: dsp_log2

### eq_shelf_db

`static inline float eq_shelf_db(float om, float A, int high)`  (line 98)

- **needs**: the same for a shelf
- **gives**: its gain there in dB
- **touches**: nothing
- **fails**: never within those ranges
- calls: dsp_log2

## effects/sdk/fx.h

### k01

`INL float k01(float x)`  (line 14)

- **needs**: nothing
- **gives**: a knob of 0 to 100 as 0 to 1
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf

### db2lin

`INL float db2lin(float db)`  (line 15)

- **needs**: nothing
- **gives**: the factor for db decibels
- **touches**: nothing
- **fails**: as dsp_exp2()
- calls: dsp_exp2

### hz_pole

`INL float hz_pole(float hz)`  (line 16)

- **needs**: hz above 0
- **gives**: how far a one pole filter of that corner moves with each sample
- **touches**: nothing
- **fails**: never
- calls: dsp_exp2

### sec_pole

`INL float sec_pole(float s, float step)`  (line 17)

- **needs**: s above 0
- **gives**: the same for a time constant of s seconds, used once each step seconds
- **touches**: nothing
- **fails**: divides by zero for s 0
- calls: dsp_exp2

### zero

`static __attribute__((noinline, unused)) void zero(float *x, uint32_t n)`  (line 19)

- **needs**: n numbers at x
- **gives**: all are 0
- **touches**: the n numbers
- **fails**: never
- calls: nothing of ours

### sane

`static __attribute__((noinline, unused)) int sane(const float *x, uint32_t n, float lim)`  (line 28)

- **needs**: n numbers at x
- **gives**: 1 when all are numbers and none is beyond lim
- **touches**: nothing
- **fails**: 0 otherwise: the effect then starts anew
- calls: nothing of ours

### noise

`INL float noise(uint32_t *seed)`  (line 38)

- **needs**: seed any number
- **gives**: -1 to 1, by chance
- **touches**: the seed
- **fails**: never
- calls: nothing of ours

### wave

`INL float wave(uint32_t ph)`  (line 44)

- **needs**: ph an angle, a whole turn being 2 to the 32nd
- **gives**: its sine within 0.1 percent
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### turns

`INL uint32_t turns(float hz, float seconds)`  (line 49)

- **needs**: hz * seconds below 1
- **gives**: that part of a turn as wave() counts
- **touches**: nothing
- **fails**: no meaning for a turn or more
- calls: nothing of ours

### flog2

`INL float flog2(float x)`  (line 52)

- **needs**: x above 0
- **gives**: log to the base 2, wrong by less than 2e-5
- **touches**: nothing
- **fails**: no meaning for 0 or less
- calls: dsp_bits, dsp_float

### lin2db

`INL float lin2db(float x)`  (line 58)

- **needs**: x 0 or more
- **gives**: its decibels
- **touches**: nothing
- **fails**: -180 for 0
- calls: flog2

### frsqrt

`INL float frsqrt(float x)`  (line 61)

- **needs**: x above 0
- **gives**: 1 / sqrt(x), wrong by less than 5e-6 of it
- **touches**: nothing
- **fails**: no meaning for 0 or less
- calls: dsp_bits, dsp_float

### frsqrts

`static __attribute__((noinline, unused)) void frsqrts(const float *restrict x, float *restrict y, int n)`  (line 69)

- **needs**: n a multiple of 4, all of x above 0
- **gives**: the same for n numbers
- **touches**: the n numbers at y
- **fails**: no meaning for 0 or less; n 0 would not end
- calls: frsqrt

### bq_low

`INL void bq_low(bq_t *k, float hz, float q, float fs)`  (line 87)

- **needs**: hz below fs / 2, q above 0
- **gives**: a low pass of second order, 1 at 0 Hz
- **touches**: the filter at k
- **fails**: no meaning outside
- calls: dsp_sincos

### bq_high

`INL void bq_high(bq_t *k, float hz, float q, float fs)`  (line 95)

- **needs**: the same
- **gives**: a high pass, 1 at the top
- **touches**: the filter at k
- **fails**: no meaning outside
- calls: dsp_sincos

### bq_band

`INL void bq_band(bq_t *k, float hz, float q, float fs)`  (line 103)

- **needs**: the same
- **gives**: a band pass, 1 at its peak
- **touches**: the filter at k
- **fails**: no meaning outside
- calls: dsp_sincos

### bq_peak

`INL void bq_peak(bq_t *k, float hz, float q, float db, float fs)`  (line 111)

- **needs**: the same
- **gives**: a bell of db decibels
- **touches**: the filter at k
- **fails**: no meaning outside
- calls: dsp_db_to_A, dsp_sincos

### bq_run

`INL float bq_run(const bq_t *restrict k, float *restrict z, float x)`  (line 118)

- **needs**: the filter at k, its memory at z
- **gives**: the filtered sample
- **touches**: the memory at z
- **fails**: a number that is none stays in the memory
- calls: nothing of ours

### bq_block

`static __attribute__((noinline, unused)) void bq_block(const bq_t *restrict k, float *restrict z, float *restrict x, int n)`  (line 125)

- **needs**: the same, n samples at x
- **gives**: all filtered, in place
- **touches**: x, the memory at z
- **fails**: as bq_run()
- calls: nothing of ours

### bq_two

`static __attribute__((noinline, unused)) void bq_two(const bq_t *restrict k, float *restrict z, const bq_t *restrict l, float *restrict q, float *restrict x, int n)`  (line 138)

- **needs**: two filters with their memories
- **gives**: the samples through both, in place
- **touches**: x, both memories
- **fails**: as bq_run()
- calls: nothing of ours

### dot

`static __attribute__((noinline, unused)) float dot(const float *a, const float *b, int n)`  (line 152)

- **needs**: n a multiple of 8, above 0
- **gives**: the sum of the products
- **touches**: nothing
- **fails**: n 0 would not end on the pedal
- calls: nothing of ours

### dot4

`static __attribute__((noinline, unused)) void dot4(const float *a, const float *x, int n, float *restrict y)`  (line 176)

- **needs**: n a multiple of 8, above 0; n + 3 numbers at x
- **gives**: the same sum at four places of x, one after another
- **touches**: the four numbers at y
- **fails**: n 0 would not end on the pedal
- calls: nothing of ours

### two_get

`INL void two_get(const two_t *p, float *restrict a, float *restrict b)`  (line 205)

- **needs**: nothing
- **gives**: the two numbers kept in one word
- **touches**: the numbers at a, b
- **fails**: never
- calls: nothing of ours

### two_put

`INL void two_put(two_t *p, float a, float b)`  (line 211)

- **needs**: nothing
- **gives**: two numbers in one word, 11 bits each and an exponent
- **touches**: the word at p
- **fails**: beyond 65504 infinity; no caller has that
- calls: nothing of ours

### half_up

`INL float half_up(uint32_t h)`  (line 218)

- **needs**: the PC's version of what the core does itself
- **gives**: the number of a half precision one
- **touches**: nothing
- **fails**: infinity and no number are read as the core reads them
- calls: dsp_bits, dsp_float

### half_down

`INL uint32_t half_down(float x)`  (line 225)

- **needs**: the PC's version
- **gives**: the nearest half precision number, ties to even
- **touches**: nothing
- **fails**: infinity beyond 65504
- calls: dsp_bits, dsp_float

### two_get#2

`INL void two_get(const two_t *p, float *restrict a, float *restrict b)`  (line 241)

- **needs**: the PC's version
- **gives**: as two_get()
- **touches**: the numbers at a, b
- **fails**: never
- calls: half_up

### two_put#2

`INL void two_put(two_t *p, float a, float b)`  (line 242)

- **needs**: the PC's version
- **gives**: as two_put()
- **touches**: the word at p
- **fails**: never
- calls: half_down

### lag4

`INL float lag4(float a, float b, float c, float d, float t)`  (line 246)

- **needs**: t 0 to 1
- **gives**: the curve through a b c d, at t between b and c
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### tap

`INL float tap(const float *restrict line, uint32_t mask, uint32_t w, float d)`  (line 252)

- **needs**: a ring of mask + 1 samples, a power of two; d from 2 to two less than its length
- **gives**: the sample d back from the next one to be written, between samples by lag4()
- **touches**: nothing
- **fails**: another d reads something else of the ring, never outside it
- calls: lag4

### weights

`INL void weights(float t, float *restrict q)`  (line 261)

- **needs**: t 0 to 1
- **gives**: the four factors of lag4() for that t
- **touches**: the four numbers at q
- **fails**: never
- calls: nothing of ours

### taps

`static __attribute__((noinline, unused)) float taps(const float *restrict line, uint32_t mask, uint32_t w, float d, float dd, float *restrict y, int n)`  (line 266)

- **needs**: n a multiple of 16; else as tap()
- **gives**: n samples in turn, d changing by dd each time; the last d
- **touches**: the n numbers at y
- **fails**: as tap(). Within -75 dB of tap() while d moves slowly, by tap() itself when fast
- calls: tap, weights

### note_ms

`INL float note_ms(float v, uint32_t beat)`  (line 331)

- **needs**: beat: a quarter's length in ms
- **gives**: the length of note value v
- **touches**: nothing
- **fails**: beat is held within 100 to 3000, v within the list
- calls: clampf

### rate_hz

`INL float rate_hz(float v, int sync, uint32_t beat, float lo, float hi)`  (line 332)

- **needs**: lo not above hi
- **gives**: hertz from the knob, or from the note when it is in step with the tempo
- **touches**: nothing
- **fails**: held within lo to hi
- calls: clampf, note_ms

## effects/sdk/kit.h

### net_opsat

`__attribute__((unused)) static void net_opsat(int p, int m, int o, int mid, float swing)`  (line 10)

- **needs**: net_begin(); nodes by number, mid a node at half the supply
- **gives**: an op-amp that stops within some 10 mV of mid +- swing
- **touches**: W: one node, one port
- **fails**: the netlist's sizes are not checked here: kit.py counts them
- calls: fexp2, net_opamp, net_port

### net_var

`__attribute__((unused)) static void net_var(int a, int b, float g)`  (line 20)

- **needs**: as above
- **gives**: a resistor the module turns while it plays (g in mS at the start)
- **touches**: W: one port
- **fails**: as net_opsat()
- calls: net_port, net_put

### net_fet

`__attribute__((unused)) static void net_fet(int pol, int d, int g, int s, float beta, float vto)`  (line 28)

- **needs**: pol 1 N, -1 P channel
- **gives**: a field effect transistor in both of its regions, as two half parabolas
- **touches**: W: two ports
- **fails**: as net_opsat()
- calls: net_port, net_put

### net_bjta

`__attribute__((unused)) static void net_bjta(int pol, int c, int b, int e, float is, float bf)`  (line 40)

- **needs**: pol 1 NPN, -1 PNP; bf above 0
- **gives**: the base-emitter part of a transistor
- **touches**: W: one port
- **fails**: as net_opsat()
- calls: net_port, net_put

### net_bjtc

`__attribute__((unused)) static void net_bjtc(int pol, int c, int b, int e, float is, float br)`  (line 51)

- **needs**: the same transistor given to net_bjta()
- **gives**: its collector junction; put last, so that it costs nothing while it is off
- **touches**: W: one port
- **fails**: as net_opsat()
- calls: net_port, net_put

### k_lin

`INL float k_lin(float k)`  (line 60)

- **needs**: nothing
- **gives**: a knob of 0 to 100 as 0 to 1
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf

### k_alog

`__attribute__((noinline, unused, optimize( ))) static float k_alog(float k)`  (line 61)

- **needs**: nothing
- **gives**: a volume pot's way, 0 to 1
- **touches**: nothing
- **fails**: held at the ends
- calls: taper_log

### k_rlog

`INL float k_rlog(float k)`  (line 62)

- **needs**: nothing
- **gives**: the same from the other end
- **touches**: nothing
- **fails**: held at the ends
- calls: k_alog

### k_pw153

`INL float k_pw153(float x)`  (line 63)

- **needs**: x above 0
- **gives**: x to the power 1.53
- **touches**: nothing
- **fails**: no meaning for 0
- calls: clog2, fexp2

### k_powb

`INL float k_powb(float b, float x)`  (line 64)

- **needs**: b above 0
- **gives**: b to the power x
- **touches**: nothing
- **fails**: as fexp2()
- calls: clog2, fexp2

### k_powm

`INL float k_powm(float x)`  (line 65)

- **needs**: x above 0
- **gives**: x to the power -0.8
- **touches**: nothing
- **fails**: no meaning for 0
- calls: clog2, fexp2

### k_min

`INL float k_min(float a, float b)`  (line 66)

- **needs**: nothing
- **gives**: the smaller
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### k_max

`INL float k_max(float a, float b)`  (line 67)

- **needs**: nothing
- **gives**: the larger
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### k_ifgt

`INL float k_ifgt(float a, float b, float x, float y)`  (line 68)

- **needs**: nothing
- **gives**: x when a is above b, else y
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### k_par

`INL float k_par(float a, float b)`  (line 69)

- **needs**: nothing
- **gives**: two resistors side by side
- **touches**: nothing
- **fails**: one of 0 counts as not there
- calls: nothing of ours

## effects/sdk/net.h

### cmax

`INL float cmax(float a, float b)`  (line 57)

- **needs**: nothing
- **gives**: the larger; the number when one is none
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### cmin

`INL float cmin(float a, float b)`  (line 68)

- **needs**: nothing
- **gives**: the smaller; the number when one is none
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### cexp2

`INL float cexp2(float a)`  (line 78)

- **needs**: nothing
- **gives**: 2 to the power a, held within -120 to 100
- **touches**: nothing
- **fails**: never
- calls: cmax, cmin, fexp2

### cexp2#2

`INL float cexp2(float a)`  (line 80)

- **needs**: a below 126
- **gives**: the same without the upper bound
- **touches**: nothing
- **fails**: nonsense above 126
- calls: cmax, fexp2

### cexpn

`INL float cexpn(float x)`  (line 86)

- **needs**: x below 126
- **gives**: 2 to the power x, quicker, as good as fexp2()
- **touches**: nothing
- **fails**: nonsense above 126
- calls: cmax, dsp_bits, dsp_float

### cexp0

`static __attribute__((noinline, optimize( ))) float cexp0(float x)`  (line 93)

- **needs**: nothing
- **gives**: the same, held below 100, one copy for the rare places
- **touches**: nothing
- **fails**: never
- calls: cexpn, cmin

### clog2

`INL float clog2(float x)`  (line 99)

- **needs**: x above 0
- **gives**: log to the base 2 within 0.01
- **touches**: nothing
- **fails**: no meaning for 0 or less
- calls: dsp_bits, dsp_float

### clog2d

`static double clog2d(double x)`  (line 106)

- **needs**: x above 0
- **gives**: the same in double, to a float's accuracy
- **touches**: nothing
- **fails**: does not end for 0 or less
- calls: nothing of ours

### climit

`INL float climit(float u, float w, float a, float k)`  (line 118)

- **needs**: as in circuit.h
- **gives**: w, or less far when that would shoot up the exponential
- **touches**: nothing
- **fails**: never
- calls: clog2, cmax

### net_begin

`static void net_begin(double gt, int nn)`  (line 202)

- **needs**: not while another netlist is being built: there is one W
- **gives**: an empty netlist of nn nodes; gt: twice the sampling rate per ms
- **touches**: W
- **fails**: never
- calls: nothing of ours

### net_st

`static void net_st(double (*G)[NET_N], int a, int b, double g)`  (line 211)

- **needs**: nodes a, b, 0 the ground
- **gives**: the conductance g between them is counted in
- **touches**: G
- **fails**: never
- calls: nothing of ours

### net_res

`__attribute__((noinline, unused)) static void net_res(int a, int b, float r)`  (line 221)

- **needs**: net_begin(); r in kOhm
- **gives**: a resistor between a and b
- **touches**: W.G
- **fails**: 0 or less: no such part
- calls: net_st

### net_rail

`__attribute__((noinline, unused)) static void net_rail(int a, float v, float r)`  (line 227)

- **needs**: a not the ground
- **gives**: a resistor from a to a supply of v volts
- **touches**: W.G, W.vr
- **fails**: 0 or less: no such part
- calls: net_res

### net_in

`__attribute__((unused)) static void net_in(int a, float gain, float dc)`  (line 236)

- **needs**: a not the ground
- **gives**: the sound, gain volts for 1, comes in at a, on top of dc
- **touches**: W
- **fails**: never
- calls: net_rail

### net_cap

`__attribute__((noinline, unused)) static void net_cap(int a, int b, float v)`  (line 242)

- **needs**: fewer than NET_M so far; v in uF
- **gives**: a capacitor
- **touches**: W: one state
- **fails**: v 0: no such part, its number is kept. The count is not checked here: kit.py sets NET_M
- calls: nothing of ours

### net_short

`__attribute__((noinline, unused)) static void net_short(int a, int b, float v)`  (line 253)

- **needs**: v above 0: as a capacitor too large to matter
- **gives**: a and b are one for the sound, apart at rest
- **touches**: W.sh
- **fails**: v 0: no such part
- calls: nothing of ours

### net_ind

`__attribute__((unused)) static void net_ind(int a, int b, float v)`  (line 262)

- **needs**: v in kH
- **gives**: a coil
- **touches**: W: one state
- **fails**: as net_cap()
- calls: net_cap

### net_port

`static int net_port(int ty, int a, int b, float is, float slope)`  (line 269)

- **needs**: fewer than NET_P so far
- **gives**: a place for a curved part between a and b; its number
- **touches**: W: one port
- **fails**: the count is not checked here
- calls: nothing of ours

### net_put

`static void net_put(int a, int k, double v)`  (line 280)

- **needs**: k from net_port()
- **gives**: port k's current goes into node a, v times
- **touches**: W.inj
- **fails**: nothing for the ground
- calls: nothing of ours

### net_bjt

`__attribute__((unused)) static void net_bjt(int pol, int c, int b, int e, float is, float bf, float br)`  (line 287)

- **needs**: pol 1 NPN, -1 PNP
- **gives**: a transistor, both junctions
- **touches**: W: two ports
- **fails**: as net_port()
- calls: net_port, net_put

### net_dio

`__attribute__((unused)) static void net_dio(int ty, int a, int b, float is, float n)`  (line 300)

- **needs**: ty CJ one diode, CA two back to back
- **gives**: it is there
- **touches**: W: one port
- **fails**: as net_port()
- calls: net_port, net_put

### net_jsat

`__attribute__((unused)) static void net_jsat(int d, int g, int s, float beta, float vto)`  (line 308)

- **needs**: nothing
- **gives**: a field effect transistor that stays in saturation
- **touches**: W: one port
- **fails**: as net_port()
- calls: net_port, net_put

### net_opamp

`__attribute__((unused)) static void net_opamp(int p, int m, int o)`  (line 315)

- **needs**: node o free to be driven
- **gives**: an ideal op-amp
- **touches**: W: one node more
- **fails**: without feedback in the circuit there is no solution: the result is then 0
- calls: nothing of ours

### net_gauss

`static NET_COLD void net_gauss(int nr)`  (line 323)

- **needs**: W.lu, W.rh hold the equations, nr right-hand sides
- **gives**: W.rh holds the solutions
- **touches**: W.lu, W.rh
- **fails**: a node nothing holds gets 0 instead of infinity
- calls: nothing of ours

### net_at

`static __attribute__((noinline)) float net_at(int a, int b, int k, double s)`  (line 366)

- **needs**: after net_solve()
- **gives**: s times the voltage between a and b for right-hand side k
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### net_solve

`static void net_solve(int ac)`  (line 371)

- **needs**: a whole netlist
- **gives**: solved for rest (0) or for the sound (1): what ports, input and capacitors do to every node
- **touches**: W.lu, W.rh
- **fails**: as net_gauss()
- calls: net_gauss, net_st

### net_offset

`static void net_offset(port_t *c, const float *vb)`  (line 403)

- **needs**: c the ports; vb their voltages at rest, or 0
- **gives**: their exponents and currents there
- **touches**: the ports at c
- **fails**: never
- calls: cexp0, clog2d, cmax

### net_turn

`static __attribute__((noinline)) void net_turn(net_t *restrict c, float g0, float g1, int anew)`  (line 437)

- **needs**: net_finish() with the matrices as built kept in c
- **gives**: the circuit with its last two capacitors as resistors of g0, g1: for parts that light or sound moves
- **touches**: c's matrices
- **fails**: never for conductances above 0
- calls: nothing of ours

### net_root

`static double net_root(double x)`  (line 469)

- **needs**: x 0 or more
- **gives**: its square root in double
- **touches**: nothing
- **fails**: no number for less than 0
- calls: nothing of ours

### net_axes

`static NET_COLD void net_axes(const int8_t *restrict at, const int n)`  (line 479)

- **needs**: W.S symmetric among the n states at at
- **gives**: those states are turned so that they no longer act on each other; W.F, W.H lead there and back
- **touches**: W.S, W.F, W.H
- **fails**: gives up after 30 rounds an axis: accuracy is less, the sound still right, as the way back fits
- calls: net_root

### net_into

`static NET_COLD void net_into(double *restrict x, int step, const double (*restrict M)[NET_M])`  (line 610)

- **needs**: W.m numbers at x, step apart
- **gives**: they are turned by M
- **touches**: the numbers at x
- **fails**: never
- calls: nothing of ours

### net_modes

`static __attribute__((noinline)) void net_modes(void)`  (line 623)

- **needs**: net_solve(1)
- **gives**: the whole circuit in states that act on each other as little as possible, so that a sample costs less
- **touches**: W.F, W.H, W.S, W.Z
- **fails**: groups that are not symmetric stay as they were
- calls: net_axes, net_into, net_root

### net_sees

`static __attribute__((noinline)) void net_sees(float *restrict to, int a, int b, double s)`  (line 685)

- **needs**: net_solve(1)
- **gives**: what the states do to the voltage from a to b, s times
- **touches**: the numbers at to
- **fails**: never
- calls: net_into

### net_finish

`static __attribute__((noinline)) void net_finish(net_t *restrict c, newton_t newton, int out, float gain, int full, const float *guess)`  (line 701)

- **needs**: a whole netlist; full 1: from rest
- **gives**: the stage plays that circuit: working point found, matrices ready; its sound goes on when only knobs moved
- **touches**: c
- **fails**: nothing is done when the netlist is the same as before. When no working point is found it plays from the best guess
- calls: cexp0, dsp_bits, net_at, net_bias, net_into, net_modes, net_offset, net_sees, net_solve

### net_step

`INL float net_step(net_t *restrict c, float in, const int nm, const int np, const newton_t newton)`  (line 878)

- **needs**: net_finish(); the audio interrupt
- **gives**: the next output sample
- **touches**: c->x, c->fails
- **fails**: after CSTUCK samples without a solution the circuit starts from rest
- calls: nothing of ours

## effects/sdk/net_cur.h

### net_play

`INL void net_play(const port_t *restrict c, const int i, const int ty, float u, float *restrict x, float *restrict y, float *restrict g, float *restrict f)`  (line 68)

- **needs**: c the ports, i one of kind ty, u its exponent
- **gives**: exponents, slope and current there, as cheap as its kind allows
- **touches**: the numbers at x, y, g, f
- **fails**: never
- calls: cexpn, cmax

### net_near

`INL int net_near(const port_t *restrict c, const int i, const int ty, float u, float n, float x, float y, float tol)`  (line 94)

- **needs**: u the guess, n the solution
- **gives**: 1 when the port's curve between them is straight enough
- **touches**: nothing
- **fails**: 0 for a number that is none
- calls: nothing of ours

### net_lim

`INL float net_lim(const port_t *restrict c, const int i, const int ty, float u, float n, float x, float y)`  (line 104)

- **needs**: as net_near()
- **gives**: n, or less far for a junction
- **touches**: nothing
- **fails**: never
- calls: climit

### net_open

`INL void net_open(const port_t *restrict c, const float *restrict p, float *restrict o, const int np)`  (line 110)

- **needs**: the ports' idle currents known
- **gives**: the open voltages with the idle ports counted in
- **touches**: the np numbers at o
- **fails**: never
- calls: nothing of ours

### net_law

`static __attribute__((noinline)) void net_law(const port_t *restrict c, const int i, const int ty, float u, float *restrict g, float *restrict f)`  (line 120)

- **needs**: as net_play(), for the search too
- **gives**: slope and current at u
- **touches**: the numbers at g, f
- **fails**: exponents are held below 100
- calls: cexp0, cmax

### net_next

`static __attribute__((noinline)) int net_next(const port_t *restrict c, const uint8_t *restrict ty, const int q, const int np, float *restrict u, const float *restrict n, float tol)`  (line 141)

- **needs**: u the guess, n the solution
- **gives**: 1 when n is good; else 0 and u is the next guess. Late in a block "good" is wider
- **touches**: u, net_extra
- **fails**: never
- calls: net_lim, net_near

### net_wide

`static void net_wide(const port_t *restrict c, const int np)`  (line 162)

- **needs**: c the ports
- **gives**: their matrix in double precision for the rare cases
- **touches**: W.k0
- **fails**: never
- calls: nothing of ours

### net_any

`static __attribute__((noinline)) int net_any(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, const float *restrict u, float *restrict j, float *restrict n, float *restrict lim)`  (line 170)

- **needs**: W.k0, p, u as above
- **gives**: one Newton step in double precision: solution n, currents j, next guess lim; 1 when n is good
- **touches**: j, n, lim
- **fails**: 0: go on from lim
- calls: net_law, net_next

### net_miss

`static __attribute__((noinline)) float net_miss(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, const float *restrict u, float *restrict f, float *restrict e)`  (line 210)

- **needs**: as net_any()
- **gives**: how far u is from solving the equations; currents at f, and at e what p would have to be
- **touches**: the numbers at f, e
- **fails**: never
- calls: net_law

### net_rescue

`static __attribute__((noinline)) int net_rescue(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict po, float *restrict u, float *restrict j, float *restrict n, const int live)`  (line 232)

- **needs**: the usual way failed at u; live 0 for the bias search
- **gives**: 1, solution and currents, by halved steps, then by walking from the last solution
- **touches**: W.k0, u, j, n, net_left
- **fails**: 0: while playing the last solution's currents once more, so that no capacitor is thrown far off
- calls: net_any, net_law, net_miss, net_wide

### net_more

`static __attribute__((noinline)) int net_more(const port_t *restrict c, float *restrict u, const int np, const int it)`  (line 304)

- **needs**: it: how many steps this sample had
- **gives**: 1: go on; at a certain step from the state at rest
- **touches**: u, net_left
- **fails**: 0 when the sample or the block has had its share: the bound on what a block can cost
- calls: nothing of ours

### net_bias

`static __attribute__((noinline)) void net_bias(port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, float *restrict v)`  (line 321)

- **needs**: K of the ports, p the open voltages without sound
- **gives**: the working point at c->w and v
- **touches**: c->w, the numbers at v
- **fails**: after all ways failed the best guess
- calls: net_any, net_rescue

### net_many

`INL int net_many(const uint8_t *m, const int q)`  (line 347)

- **needs**: m what each port sees, constants
- **gives**: 1 when more than three ports count: then other code is cheaper
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### CK_step

`INL int CPT(CK, step)(const port_t *restrict c, const float *restrict p, float *restrict u, float *restrict j, float *restrict n, const int q, const float tol)`  (line 358)

- **needs**: u the guess; the first q ports of this circuit's own arrangement, written out by the compiler
- **gives**: one step: solution n, currents j; 1 when good, else u is the next guess
- **touches**: u, j, n
- **fails**: 0: go on; with NET_SKIP and the block's time used up, 0 whatever else: u is then where the next sample starts
- calls: cmax, net_lim, net_near, net_next, net_play

### CK_some

`static __attribute__((noinline)) int CPT(CK, some)(const port_t *restrict c, const float *restrict p, float *restrict u, float *restrict j, float *restrict n, const float tol)`  (line 474)

- **needs**: as CK_step(), when some of the usually idle ports conduct
- **gives**: the same with those ports counted in
- **touches**: u, j, n
- **fails**: 0: go on
- calls: nothing of ours

### CK_whole

`static __attribute__((noinline)) int CPT(CK, whole)(const port_t *restrict c, const float *restrict p, float *restrict u, float *restrict j, float *restrict n, const float tol)`  (line 491)

- **needs**: as CK_step(), when a transistor saturates or an op-amp reaches its rail
- **gives**: the same with all ports
- **touches**: u, j, n
- **fails**: 0: go on
- calls: net_any, net_open, net_wide

### CK

`NET_CALL int CK(port_t *restrict c, const float *restrict p, float *restrict j)`  (line 513)

- **needs**: c the ports as net_finish() left them, p the open voltages without the idle ports' share; the audio interrupt
- **gives**: the ports' currents j for this sample and a guess for the next; how many steps it took, 256 more when idle ports counted
- **touches**: c->u, c->w, j, net_left, net_extra
- **fails**: 0: no solution, j are the last ones that were; with NET_SKIP and the block's time used up j says nothing, the step has to be left out, and c->u goes on searching
- calls: cmax, cmin, net_more, net_rescue

### net_ftap

`INL float net_ftap(net_t *restrict c, float in, float *restrict tap, const uint32_t tl, const uint32_t tq, const int to, const int nm, const int np, const netcur_t newton, const uint32_t *zd, const uint32_t *zc, const uint32_t *za, const uint32_t ze, const uint32_t zb, const uint32_t zl, const uint32_t zq, const int zo, const int ni)`  (line 629)

- **needs**: net_finish(); the constants that say which entries are not 0; the audio interrupt
- **gives**: the circuit's next output sample (and one more at tap) for the input in
- **touches**: c->x, c->fails, the number at tap
- **fails**: a sample without a solution keeps the last currents; after CSTUCK of them the circuit starts from rest: a click, not a hang
- calls: nothing of ours

## effects/sdk/net_fast.h

### net_any

`static __attribute__((noinline)) int net_any(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, const float *restrict u, float *restrict g, float *restrict r, float *restrict n, float *restrict lim)`  (line 23)

- **needs**: a circuit's ports at c, np of them; p the open voltages, u the present guess
- **gives**: one Newton step: the solution n, where to go next in lim; 1 when n is good enough
- **touches**: g, r, n, lim
- **fails**: 0: go on from lim
- calls: cexp2, climit, cmax

### net_border

`static __attribute__((noinline, unused)) void net_border(const port_t *restrict c, const float *restrict M, const int np, const int q, unsigned on, const float *restrict g, const float *restrict r, float *restrict n)`  (line 87)

- **needs**: M the factors for the first q ports; on: which of the others conduct
- **gives**: the solution n with those ports in it
- **touches**: n
- **fails**: never for a circuit of real parts
- calls: nothing of ours

### net_miss

`static __attribute__((noinline)) float net_miss(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, const float *restrict u, float *restrict f)`  (line 149)

- **needs**: as net_any()
- **gives**: how far u is from solving the equations, as a sum of squares; the currents at f
- **touches**: the numbers at f
- **fails**: never
- calls: cexp2, cmax

### net_rescue

`static __attribute__((noinline)) int net_rescue(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, float *restrict u, float *restrict g, float *restrict r, float *restrict n, int maxit)`  (line 172)

- **needs**: the usual way has failed; maxit CMAXIT while playing
- **gives**: 1 and the solution at n, by smaller steps or by walking from the last solution
- **touches**: u, g, r, n, net_left
- **fails**: 0 when the block's time for searching is used up: the last solution then stays
- calls: net_any, net_miss

### CK_solve

`INL void CPT(CK, solve)(const port_t *restrict c, const float *restrict p, const float *restrict u, float *restrict x, float *restrict y, float *restrict g, float *restrict r, float *restrict n, float (*restrict M)[CP], const int q)`  (line 231)

- **needs**: u the guess, the first q ports
- **gives**: one Newton step for them: n the solution, M its factors
- **touches**: x, y, g, r, n, M
- **fails**: never for a circuit of real parts
- calls: cexp2, cmax

### CK_still

`INL int CPT(CK, still)(const port_t *restrict c, const float *restrict u, const float *restrict x, const float *restrict y, const float *restrict n, const int q, const float tol)`  (line 303)

- **needs**: after CK_solve()
- **gives**: 1 when n is as good as u's straight line promises
- **touches**: nothing
- **fails**: 0: go on
- calls: nothing of ours

### CK

`static __attribute__((noinline)) int CK(port_t *restrict c, const float *restrict p, float *restrict v, float *restrict fo, int maxit)`  (line 319)

- **needs**: c the ports, p the open voltages; the audio interrupt
- **gives**: the ports' voltages v and currents fo, a guess for the next sample; not 0 when solved
- **touches**: c, v, fo
- **fails**: 0: the best estimate, no guess beyond it
- calls: cexp2, clampf, climit, net_border, net_miss, net_rescue

### net_fstep

`INL float net_fstep(net_t *restrict c, float in, const int nm, const int np, const newton_t newton, const uint32_t *zd, const uint32_t *zc, const uint32_t *za, const uint32_t ze, const uint32_t zb, const uint32_t zl, const uint32_t zq, const int zo)`  (line 422)

- **needs**: net_finish(); the constants that say which entries are not 0
- **gives**: the circuit's next output sample
- **touches**: c->x, c->fails
- **fails**: after CSTUCK samples without a solution the circuit starts from rest
- calls: nothing of ours

## effects/sdk/net_newton.h

### CK_solve

`INL void CPT(CK, solve)(const port_t *restrict c, const float *restrict p, const float *restrict u, float *restrict x, float *restrict y, float *restrict g, float *restrict r, float *restrict n, const int q)`  (line 18)

- **needs**: u the guess, the first q ports
- **gives**: one Newton step for them: n the solution
- **touches**: x, y, g, r, n
- **fails**: never for a circuit of real parts
- calls: cexp2, cmax

### CK_still

`INL int CPT(CK, still)(const port_t *restrict c, const float *restrict u, const float *restrict x, const float *restrict y, const float *restrict n, const int q)`  (line 84)

- **needs**: after CK_solve()
- **gives**: 1 when n is as good as u's straight line promises
- **touches**: nothing
- **fails**: 0: go on
- calls: nothing of ours

### CK_miss

`static __attribute__((noinline)) float CPT(CK, miss)(const port_t *restrict c, const float *restrict p, const float *restrict u, float *restrict f)`  (line 100)

- **needs**: as above
- **gives**: how far u is from solving the equations; the currents at f
- **touches**: the numbers at f
- **fails**: never
- calls: cexp2, cmax

### CK_hard

`static __attribute__((noinline)) void CPT(CK, hard)(const port_t *restrict c, const float *restrict p, float *restrict u, float *restrict x, float *restrict y, float *restrict g, float *restrict r, float *restrict n)`  (line 120)

- **needs**: the usual steps found nothing
- **gives**: u a step on along Newton's direction, halved until the equations are missed by less
- **touches**: u, x, y, g, r, n
- **fails**: after 14 halvings the smallest one
- calls: nothing of ours

### CK

`static __attribute__((noinline)) int CK(port_t *restrict c, const float *restrict p, float *restrict v, float *restrict fo, int maxit)`  (line 136)

- **needs**: c the ports, p the open voltages; the audio interrupt
- **gives**: the ports' voltages v and currents fo, a guess for the next sample; not 0 when solved
- **touches**: c, v, fo
- **fails**: 0: the best estimate, no guess beyond it
- calls: clampf, climit

## effects/sdk/pedal.h

### popt

`static __attribute__((noinline, unused, optimize( ))) void popt( INL void popt( float v, float lo, float hi, float scale, float *out)`  (line 15)

- **needs**: lo above 0
- **gives**: the part takes the knob's value, held within lo to hi, in the solver's units
- **touches**: the number at out
- **fails**: 0 or less: the part stays as built
- calls: clampf

### pick

`INL int pick(float v, int n)`  (line 25)

- **needs**: n at least 1
- **gives**: a switch knob's position, 0 to n - 1
- **touches**: nothing
- **fails**: held at the ends
- calls: clampf

### pot

`INL float pot(float r)`  (line 26)

- **needs**: nothing
- **gives**: the resistance, but never less than what a wiper keeps
- **touches**: nothing
- **fails**: never
- calls: nothing of ours

### clear

`static void clear(void)`  (line 28)

- **needs**: nothing
- **gives**: the filters around the circuit are silent
- **touches**: F.up, F.dn
- **fails**: never
- calls: nothing of ours

### restart

`static void restart(const float *params)`  (line 35)

- **needs**: NK knob values at params
- **gives**: the pedal as just switched on, with these knobs
- **touches**: all of its state
- **fails**: never
- calls: clear, design

### rate

`INL void rate(float *x, int m, const int a, const int b)`  (line 45)

- **needs**: m samples at the base rate at x, a and b constants
- **gives**: they are at 2 to the b times the base rate instead of 2 to the a
- **touches**: x, the filters of the steps between
- **fails**: never
- calls: down2, up2

### ctl

`void ctl(const float *params, const uint32_t *word)`  (line 60)

- **needs**: the main loop, the sound faded out; params the block's 15 knobs
- **gives**: the pedal starts from rest
- **touches**: all of its state
- **fails**: never. word is not used: a circuit knows no tempo
- calls: restart

### proc

`void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)`  (line 66)

- **needs**: the audio interrupt; buf n frames in pairs (the left counts), params the live knobs
- **gives**: the circuit's sound in both sides; a knob that moved is taken over first
- **touches**: buf, the pedal's state
- **fails**: switched off it changes nothing; a sound that is no number or beyond 10000 gives one block of silence and a new start; output held within 8 (18 dB over full scale)
- calls: clampf, design, down2, dsp_bits, restart, run, up2
