# Contracts: circuits

**needs**: the caller's duty. **gives**: what holds afterwards, and the value. **touches**: all it changes. **fails**: what it does when something goes wrong. The lines below them come from the source by themselves.

## circuits/gen/18v_boost.c

### design

`static void design(const float *p, int full)`  (line 56)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 134)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (preamplifier and tone stage): 11 capacitors, 6 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 142)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (volume): 0 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 150)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: preamplifier and tone stage
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

### run_low

`static void run_low(float *x, int n)`  (line 156)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: volume
- **touches**: x, S
- **fails**: never
- calls: run1

## circuits/gen/70s_drive.c

### design

`static void design(const float *p, int full)`  (line 64)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 140)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (two-transistor preamplifier and tone stage): 12 capacitors, 6 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 148)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (volume): 0 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 156)

- **needs**: n samples in volts at the base rate
- **gives**: two-transistor preamplifier and tone stage, volume, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1

## circuits/gen/amp_drive.c

### design

`static void design(const float *p, int full)`  (line 57)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_par, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 125)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first stage): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 133)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (clippers): 1 capacitor, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 141)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (second stage, tone, volume): 4 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 149)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first stage, clippers, second stage, tone, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/arena.c

### design

`static void design(const float *p, int full)`  (line 57)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_cap, net_dio, net_fet, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 208)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input, Sens, compressor, Dist and Edge: filter, amplifier, LEDs, speaker filter 1, speaker filter 2, speaker filter 3, Clean 1, Clean 2 and its filter
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: nothing of ours

## circuits/gen/balance_fuzz.c

### design

`static void design(const float *p, int full)`  (line 51)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 111)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the whole pedal): 6 capacitors, 7 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 119)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: the whole pedal
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/bark_brit.c

### design

`static void design(const float *p, int full)`  (line 56)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_cap, net_dio, net_fet, net_finish, net_in, net_opamp, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 142)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first JFET, Gain): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 150)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (cold clipper): 2 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 158)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (third JFET, tone controls, output filter, Master): 6 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 166)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first JFET, Gain, cold clipper, third JFET, tone controls, output filter, Master
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/bass_combo.c

### design

`static void design(const float *p, int full)`  (line 48)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: the 3 circuit parts of A large American bass amp made of six JFETs worked out from the part values and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: fsqrt, k_alog, k_ifgt, k_max, k_min, net_begin, net_cap, net_dio, net_fet, net_finish, net_in, net_ind, net_jsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 172)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first pair, Gain): 5 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 180)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second pair, Bass and Treble): 6 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 188)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (third pair, Volume): 5 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 196)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: A large American bass amp made of six JFETs: first pair, Gain, second pair, Bass and Treble, third pair, Volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/bass_direct.c

### design

`static void design(const float *p, int full)`  (line 49)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_cap, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 225)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input; also the clean way to Blend, scoop, Presence, Drive, speaker filter, speaker filter, second half, and a dip at 430 Hz, Blend and Level, from the effect, Blend and Level, from the clean bass, amplifier behind Level, Bass, Treble
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: nothing of ours

## circuits/gen/bass_direct2.c

### design

`static void design(const float *p, int full)`  (line 55)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: the 10 circuit parts of A bass preamplifier for the mixer with a Mid control and two switches worked out from the part values and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 247)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: A bass preamplifier for the mixer with a Mid control and two switches: input; also the clean way to Blend, scoop, Presence, Drive, speaker filter, speaker filter, second half, Blend and Level, from the effect, Blend and Level, from the clean bass, amplifier behind Level, Mid, Bass, Treble
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: nothing of ours

## circuits/gen/bass_fuzz.c

### design

`static void design(const float *p, int full)`  (line 48)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 99)

- **needs**: n samples in volts at 176.4 kHz; c part 1 by design()
- **gives**: part 1 (the whole pedal): 6 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 107)

- **needs**: n samples in volts at 176.4 kHz
- **gives**: the whole pedal
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/bass_grind.c

### design

`static void design(const float *p, int full)`  (line 62)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: fsqrt, k_alog, k_ifgt, k_lin, k_max, net_begin, net_cap, net_dio, net_fet, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 205)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input buffer; its output is also the clean path, JFET stage with a JFET as its load, notch, Attack, op-amp, Drive, CMOS inverter, Grunt, Era and the low-passes, output
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: nothing of ours

## circuits/gen/bass_octave.c

### drive

`static float drive(float e, float bz)`  (line 58)

- **needs**: Y
- **gives**: the current through the bridge transistors and the transformer
- **touches**: X.v, X.w, X.c
- **fails**: its steps are bounded; bridge() begins from the last sample
- calls: nothing of ours

### bridge

`static float bridge(float u0)`  (line 90)

- **needs**: Y; u0 the driver's voltage
- **gives**: the voltage across the diodes' side for this sample
- **touches**: X
- **fails**: X.cold: starts from u0
- calls: drive

### design

`static void design(const float *p, int full)`  (line 125)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_opamp, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 270)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input transistor (its emitter, d: the clean bass), Sensitivity, gain, phase splitter, follower, two-voice filter, mixer, output; and the driver transistors, the transformer's sides and the splitter, by bridge()
- **touches**: x, S, X
- **fails**: X.cold: it begins anew from the first sample
- calls: bridge

## circuits/gen/belt_pre.c

### design

`static void design(const float *p, int full)`  (line 50)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_max, net_begin, net_cap, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 115)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (input, gain op-amp): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 123)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (Baxandall tone stage): 4 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 131)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input, gain op-amp, Baxandall tone stage
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/bias_fuzz.c

### design

`static void design(const float *p, int full)`  (line 62)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_lin, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 120)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the whole pedal): 9 capacitors, 6 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 128)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: the whole pedal
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/big_brit.c

### design

`static void design(const float *p, int full)`  (line 59)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: the 4 circuit parts of A big 1970s British amp made of six JFETs worked out from the part values and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: fsqrt, k_alog, k_ifgt, k_lin, k_max, k_min, net_begin, net_cap, net_dio, net_fet, net_finish, net_in, net_ind, net_jsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 168)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first pair): 3 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 176)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (follower, Voice, Gain): 7 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 184)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (second pair): 3 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 192)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (follower, Tone, Volume): 2 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 200)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: A big 1970s British amp made of six JFETs: first pair, follower, Voice, Gain, second pair, follower, Tone, Volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2, run3

## circuits/gen/big_clean.c

### design

`static void design(const float *p, int full)`  (line 47)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, net_begin, net_cap, net_fet, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 103)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first JFET): 3 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 111)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second JFET, Volume): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 119)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first JFET, second JFET, Volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/blend_fuzz.c

### design

`static void design(const float *p, int full)`  (line 61)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 162)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (input transistors): 3 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 170)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (Sustain, splitter, two diodes, clipper, tone control or Boost, Level, last transistor, Blend): 12 capacitors, 8 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 178)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input transistors, Sustain, splitter, two diodes, clipper, tone control or Boost, Level, last transistor, Blend
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/bloom_drive.c

### design

`static void design(const float *p, int full)`  (line 56)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 116)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (clipping stage): 3 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 124)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (tone stage, volume): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 132)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: clipping stage, tone stage, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/body_drive.c

### design

`static void design(const float *p, int full)`  (line 55)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_par, net_begin, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 120)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (buffer, clipping stage): 5 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 128)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second stage, volume): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 136)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: buffer, clipping stage, second stage, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/boost_sustn.c

### design

`static void design(const float *p, int full)`  (line 62)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_max, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 186)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (germanium booster, first Distortion): 3 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 194)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (the whole circuit): 8 capacitors, 5 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 202)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (the whole circuit): 7 capacitors, 6 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 210)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: germanium booster, first Distortion, the whole circuit, the whole circuit
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/brit_box.c

### design

`static void design(const float *p, int full)`  (line 55)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 135)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first stage): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 143)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second stage): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 151)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (LEDs, tone stack, level): 7 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 159)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first stage, second stage, LEDs, tone stack, level
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/chewy_fuzz.c

### design

`static void design(const float *p, int full)`  (line 64)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 155)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (buffer, two transistors): 7 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 163)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (clippers, tone control): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 171)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (op-amp, Volume): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 179)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: buffer, two transistors, clippers, tone control
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

### run_low

`static void run_low(float *x, int n)`  (line 186)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: op-amp, Volume
- **touches**: x, S
- **fails**: never
- calls: run2

## circuits/gen/chime.c

### design

`static void design(const float *p, int full)`  (line 54)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: the 3 circuit parts of A chiming British combo amp made of a transistor and five JFETs worked out from the part values and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: fsqrt, k_alog, k_lin, k_max, k_min, k_rlog, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_fet, net_finish, net_in, net_ind, net_jsat, net_opamp, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 169)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (transistor, Gain): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 177)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (first pair): 5 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 185)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (second pair, Tone, follower, Volume): 8 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 193)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: A chiming British combo amp made of a transistor and five JFETs: transistor, Gain, first pair, second pair, Tone, follower, Volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/chorus.c

### design

`static void design(const float *p, int full)`  (line 57)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, k_par, net_begin, net_bjta, net_cap, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 169)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input and pre-emphasis, filter in front of the delay chip, filter behind it, mixer; IN is dry + wet as currents into 47 k; and the oscillator and the delay chip as a line, read between samples
- **touches**: x, S, X, line
- **fails**: a clock that makes no sense begins at 0; what is no number is not written into the line
- calls: dsp_finite, ftanh

## circuits/gen/clean_boost.c

### design

`static void design(const float *p, int full)`  (line 49)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_max, net_begin, net_cap, net_finish, net_in, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 90)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (op-amp): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 98)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: op-amp
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/clear_blues.c

### design

`static void design(const float *p, int full)`  (line 63)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_max, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 130)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (clipping stage): 5 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 138)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (treble cut, second stage): 2 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 146)

- **needs**: n samples in volts, at its own rate (RT2); c part 3 by design()
- **gives**: part 3 (volume): 1 capacitor, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 154)

- **needs**: n samples in volts at the base rate
- **gives**: clipping stage, treble cut, second stage, volume, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1, run2

## circuits/gen/clear_boost.c

### design

`static void design(const float *p, int full)`  (line 73)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_lin, k_max, net_begin, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 153)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (buffer, clipping stage): 3 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 161)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (tone control): 5 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 169)

- **needs**: n samples in volts, at its own rate (RT2); c part 3 by design()
- **gives**: part 3 (level and output buffer): 1 capacitor, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 177)

- **needs**: n samples in volts at the base rate
- **gives**: buffer, clipping stage, tone control, level and output buffer, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1, run2

## circuits/gen/clear_drive.c

### design

`static void design(const float *p, int full)`  (line 57)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_max, k_par, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 117)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (clipping stage): 4 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 125)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (treble cut, second stage, volume): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 133)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: clipping stage, treble cut, second stage, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/console.c

### design

`static void design(const float *p, int full)`  (line 60)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_ind, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 192)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (gain): 5 capacitors, 5 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 200)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (High and Low): 6 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 208)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (Mid): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 216)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (high-pass filter, Fader): 3 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run4

`static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)`  (line 224)

- **needs**: n samples in volts at 88.2 kHz; c part 5 by design()
- **gives**: part 5 (output stage and transformer, Level): 4 capacitors, 5 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 232)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: gain, High and Low, Mid, high-pass filter, Fader, output stage and transformer, Level
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2, run3, run4

## circuits/gen/contour.c

### design

`static void design(const float *p, int full)`  (line 57)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 156)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first stage): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 164)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second stage): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 172)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (diodes, bass and treble, recovery stage): 6 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 180)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (Contour, output stage, volume): 4 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 188)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first stage, second stage, diodes, bass and treble, recovery stage, Contour, output stage, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2, run3

## circuits/gen/cream_drive.c

### design

`static void design(const float *p, int full)`  (line 59)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 146)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (buffer, first clipping stage): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 154)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second clipping stage): 2 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 162)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (tone control and volume): 7 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 170)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: buffer, first clipping stage, second clipping stage, tone control and volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/dark_delay.c

### design

`static void design(const float *p, int full)`  (line 54)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, k_powb, net_begin, net_cap, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### at

`INL float at(int i)`  (line 179)

- **needs**: nothing
- **gives**: a sample of the line in volts
- **touches**: nothing
- **fails**: the place is taken round the ring
- calls: nothing of ours

### run

`static void run(float *x, int n)`  (line 181)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input and pre-emphasis, filter in front of the delay chip, filters behind it, feedback coupling, coupling to the mixer, mixer; and the delay chip as a line of 16 bit numbers at half the rate, with its feedback and compander
- **touches**: x, S, X, line
- **fails**: a state that makes no sense begins at rest
- calls: at, ftanh

## circuits/gen/depth_fuzz.c

### design

`static void design(const float *p, int full)`  (line 53)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 113)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the whole pedal): 7 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 121)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: the whole pedal
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/desk_fuzz.c

### design

`static void design(const float *p, int full)`  (line 49)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_ind, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 107)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (two transistors in a loop, transformer, Level): 9 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 115)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: two transistors in a loop, transformer, Level
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/direct.c

### design

`static void design(const float *p, int full)`  (line 76)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_ifgt, k_lin, k_par, net_begin, net_cap, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 207)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (input, the three amplifiers' first filters, Drive): 8 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 215)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (first gain stage): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 223)

- **needs**: n samples in volts, at its own rate (RT2); c part 3 by design()
- **gives**: part 3 (second gain stage): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 231)

- **needs**: n samples in volts, at its own rate (RT3); c part 4 by design()
- **gives**: part 4 (speaker filter, microphone, Level): 9 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run4

`static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)`  (line 239)

- **needs**: n samples in volts, at its own rate (RT4); c part 5 by design()
- **gives**: part 5 (Low, High, output): 5 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 247)

- **needs**: n samples in volts at the base rate
- **gives**: input, the three amplifiers' first filters, Drive, first gain stage, second gain stage, speaker filter, microphone, Level, Low, High, output, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1, run2, run3, run4

## circuits/gen/doom_fuzz.c

### design

`static void design(const float *p, int full)`  (line 61)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_jsat, net_opamp, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 188)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (discrete op-amp): 3 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 196)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (phase splitter, octave pair, clippers): 13 capacitors, 6 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 204)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (Treble, Bass): 3 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 212)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (Level): 1 capacitor, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 220)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: discrete op-amp, phase splitter, octave pair, clippers
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

### run_low

`static void run_low(float *x, int n)`  (line 229)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: Treble, Bass, Level
- **touches**: x, S
- **fails**: never
- calls: run2, run3

## circuits/gen/doom_sustain.c

### design

`static void design(const float *p, int full)`  (line 60)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 179)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (booster, Fuzz): 5 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 187)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (first clipper): 5 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 195)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (second clipper): 5 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 203)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (tone control with High, last stage): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 211)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: booster, Fuzz, first clipper, second clipper, tone control with High, last stage
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2, run3

## circuits/gen/double_grind.c

### design

`static void design(const float *p, int full)`  (line 54)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_rlog, net_begin, net_cap, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 229)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input follower; its output is also the clean path, ten times, Low, Hi-mid, Drive, Omega, Alpha with its notch, dip, Bass, Treble, Mid, output
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: nothing of ours

## circuits/gen/env_filter.c

### ldr

`static float ldr(float i)`  (line 48)

- **needs**: i the lamp's current in mA
- **gives**: the photocell's resistance in kOhm
- **touches**: nothing
- **fails**: a current below its least counts as that
- calls: nothing of ours

### design

`static void design(const float *p, int full)`  (line 56)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_par, k_powb, k_powm, ldr, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 131)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input amplifier, output; and the envelope, lamp and photocell, and the filter they move
- **touches**: x, S, X
- **fails**: a state that makes no sense begins at rest
- calls: ldr

## circuits/gen/feed_dist.c

### design

`static void design(const float *p, int full)`  (line 58)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### feed

`static float feed(float x)`  (line 163)

- **needs**: one sample at the base rate
- **gives**: the tone of the second player: 0 while Press is off, else at the pitch caught
- **touches**: T, U
- **fails**: no pitch: it goes on with the last one
- calls: nothing of ours

### run

`static void run(float *x, int n)`  (line 236)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: mixer and transistor booster, op-amp stage, diodes, tone, follower, level; and the listener that catches the pitch, and its tone added before the first stage
- **touches**: x, S, T, U
- **fails**: a state that makes no sense begins at rest
- calls: feed

## circuits/gen/film_wah.c

### design

`static void design(const float *p, int full)`  (line 45)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: the one circuit part of A slow, thick wah of our own worked out from the part values and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: dsp_bits, k_alog, k_ifgt, k_lin, net_begin, net_bjta, net_cap, net_finish, net_in, net_ind, net_rail, net_res, net_turn

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 108)

- **needs**: n samples in volts at 44.1 kHz; c part 1 by design()
- **gives**: part 1 (wah): 7 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 116)

- **needs**: n samples in volts at 44.1 kHz
- **gives**: A slow, thick wah of our own: wah
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/first_fuzz.c

### design

`static void design(const float *p, int full)`  (line 47)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 104)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the whole pedal): 6 capacitors, 6 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 112)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: the whole pedal
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/flange.c

### design

`static void design(const float *p, int full)`  (line 58)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, k_powb, net_begin, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 233)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input and pre-emphasis, feed of the limiter; out: minus its current times 47 k, feedback into the limiter, the same way, limiter; IN: the two currents, already times -47 k, so it follows, filter in front of the delay chip, filters behind it, coupling to the mixer, mixer; and the oscillator, the limiter and the short line with its feedback
- **touches**: x, S, X, line
- **fails**: a state that makes no sense begins at rest
- calls: dsp_finite, ftanh

## circuits/gen/flat_sustain.c

### design

`static void design(const float *p, int full)`  (line 59)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 176)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (booster, Sustain): 5 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 184)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (first clipper): 5 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 192)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (second clipper): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 200)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: booster, Sustain, first clipper, second clipper
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/focus_fuzz.c

### design

`static void design(const float *p, int full)`  (line 54)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 162)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the whole circuit): 12 capacitors, 7 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 170)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (the whole circuit): 8 capacitors, 5 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 178)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: the whole circuit, the whole circuit
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/follow_dist.c

### design

`static void design(const float *p, int full)`  (line 67)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_max, k_powb, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res, net_var

### run

`static void run(float *x, int n)`  (line 176)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: Gain, envelope detector, distorting op-amp, photocoupler across its feedback, diodes, Tone, Level
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: nothing of ours

## circuits/gen/free_filter.c

### ldr

`static float ldr(float i)`  (line 41)

- **needs**: i the lamp's current in mA
- **gives**: the photocell's resistance in kOhm
- **touches**: nothing
- **fails**: a current below its least counts as that
- calls: cmin

### design

`static void design(const float *p, int full)`  (line 49)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_min, k_par, k_powb, k_powm, ldr, net_begin, net_cap, net_dio, net_finish, net_in, net_opamp, net_res

### run

`static void run(float *x, int n)`  (line 126)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input, output; and the envelope, lamp and photocell, and the filter they move
- **touches**: x, S, X
- **fails**: a state that makes no sense begins at rest
- calls: ldr

## circuits/gen/full_drive.c

### design

`static void design(const float *p, int full)`  (line 69)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_powb, net_begin, net_cap, net_dio, net_finish, net_in, net_jsat, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 181)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (input transistor): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 189)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (clipper): 3 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 197)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (hard diodes, filter, Spectrum): 9 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 205)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (treble stage, Level): 4 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 213)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input transistor, clipper, hard diodes, filter, Spectrum, treble stage, Level
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2, run3

## circuits/gen/full_drive_2.c

### design

`static void design(const float *p, int full)`  (line 67)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_par, k_powb, net_begin, net_cap, net_dio, net_finish, net_in, net_jsat, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 199)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (input transistor): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 207)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (clipper): 5 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 215)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (hard diodes, filter, Spectrum, Mid): 13 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 223)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (treble stage, Level): 5 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 231)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input transistor, clipper, hard diodes, filter, Spectrum, Mid, treble stage, Level
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2, run3

## circuits/gen/glam_fuzz.c

### design

`static void design(const float *p, int full)`  (line 51)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 129)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the whole circuit): 11 capacitors, 7 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 137)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: the whole circuit
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/glass_pre.c

### design

`static void design(const float *p, int full)`  (line 48)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_cap, net_fet, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 118)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first pair, Gain): 3 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 126)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second pair, tone, volume): 4 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 134)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first pair, Gain, second pair, tone, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/halo_fuzz.c

### design

`static void design(const float *p, int full)`  (line 56)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_ifgt, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 133)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (whole fuzz): 7 capacitors, 7 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 141)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (booster, Volume): 2 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 149)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: whole fuzz, booster, Volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/hard_dist.c

### design

`static void design(const float *p, int full)`  (line 73)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_lin, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 162)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (buffer, transistor booster): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 170)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (op-amp stage): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 178)

- **needs**: n samples in volts, at its own rate (RT2); c part 3 by design()
- **gives**: part 3 (diodes, tone, level): 4 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 186)

- **needs**: n samples in volts, at its own rate (RT3); c part 4 by design()
- **gives**: part 4 (output buffer): 1 capacitor, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 194)

- **needs**: n samples in volts at the base rate
- **gives**: buffer, transistor booster, op-amp stage, diodes, tone, level, output buffer, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1, run2, run3

## circuits/gen/heavy_dist.c

### design

`static void design(const float *p, int full)`  (line 62)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 190)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (input and two transistor stages): 7 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 198)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (asymmetric clipping stage): 2 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 206)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (germanium pair in series, second clipper): 3 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 214)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (gyrator filters): 7 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run4

`static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)`  (line 222)

- **needs**: n samples in volts at 88.2 kHz; c part 5 by design()
- **gives**: part 5 (level, output buffer): 1 capacitor, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 230)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input and two transistor stages, asymmetric clipping stage, germanium pair in series, second clipper
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

### run_low

`static void run_low(float *x, int n)`  (line 238)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: gyrator filters, level, output buffer
- **touches**: x, S
- **fails**: never
- calls: run3, run4

## circuits/gen/heavy_sustn.c

### design

`static void design(const float *p, int full)`  (line 56)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_opamp, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 180)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (booster, Sustain): 7 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 188)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (first clipper): 5 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 196)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (second clipper): 4 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 204)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (Bass and Treble, follower, last stage): 6 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 212)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: booster, Sustain, first clipper, second clipper, Bass and Treble, follower, last stage
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2, run3

## circuits/gen/hot_brit.c

### design

`static void design(const float *p, int full)`  (line 55)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_par, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 123)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first stage): 4 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 131)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second stage): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 139)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (LEDs, tone, presence, volume): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 147)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first stage, second stage, LEDs, tone, presence, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/light_drive.c

### design

`static void design(const float *p, int full)`  (line 56)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 118)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (clipping stage): 4 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 126)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second stage, tone, volume): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 134)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: clipping stage, second stage, tone, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/logic_drive.c

### design

`static void design(const float *p, int full)`  (line 49)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: fsqrt, k_alog, k_ifgt, k_lin, k_par, net_begin, net_cap, net_fet, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 105)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first inverter): 3 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 113)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second inverter, volume): 2 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 121)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first inverter, second inverter, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/mid_preamp.c

### design

`static void design(const float *p, int full)`  (line 74)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_lin, k_max, k_par, net_begin, net_bjta, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 178)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (buffer, clipping stage, fixed tone stage): 6 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 186)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (second gain stage): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 194)

- **needs**: n samples in volts, at its own rate (RT2); c part 3 by design()
- **gives**: part 3 (tone control): 4 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 202)

- **needs**: n samples in volts, at its own rate (RT3); c part 4 by design()
- **gives**: part 4 (volume, output buffer): 0 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 210)

- **needs**: n samples in volts at the base rate
- **gives**: buffer, clipping stage, fixed tone stage, second gain stage, tone control, volume, output buffer, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1, run2, run3

## circuits/gen/mid_sweep.c

### design

`static void design(const float *p, int full)`  (line 69)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, k_par, net_begin, net_bjta, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 224)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (mid hump before the clipping): 8 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 232)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (Dist stage): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 240)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (diodes to ground): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 248)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (two resonant peaks): 4 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run4

`static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)`  (line 256)

- **needs**: n samples in volts at 88.2 kHz; c part 5 by design()
- **gives**: part 5 (High and Low): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run5

`static __attribute__((noinline)) void run5(net_t *restrict c, float *restrict x, int n)`  (line 264)

- **needs**: n samples in volts at 88.2 kHz; c part 6 by design()
- **gives**: part 6 (Middle and Mid Freq, Level): 4 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 272)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: mid hump before the clipping, Dist stage, diodes to ground
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

### run_low

`static void run_low(float *x, int n)`  (line 280)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: two resonant peaks, High and Low, Middle and Mid Freq, Level
- **touches**: x, S
- **fails**: never
- calls: run3, run4, run5

## circuits/gen/modern_brit.c

### design

`static void design(const float *p, int full)`  (line 82)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_par, k_rlog, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 200)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (input stage): 1 capacitor, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 208)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (Tight, Gain stage with LEDs): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 216)

- **needs**: n samples in volts, at its own rate (RT2); c part 3 by design()
- **gives**: part 3 (second clipping stage): 2 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 224)

- **needs**: n samples in volts, at its own rate (RT3); c part 4 by design()
- **gives**: part 4 (trimmer stage, Presence, hard clipping, Treble): 3 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run4

`static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)`  (line 232)

- **needs**: n samples in volts, at its own rate (RT4); c part 5 by design()
- **gives**: part 5 (Bass): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 240)

- **needs**: n samples in volts at the base rate
- **gives**: input stage, Tight, Gain stage with LEDs, second clipping stage, trimmer stage, Presence, hard clipping, Treble, Bass, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1, run2, run3, run4

## circuits/gen/modern_lead.c

### design

`static void design(const float *p, int full)`  (line 62)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 143)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first stage): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 151)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second stage): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 159)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (clippers, tone, presence): 3 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 167)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (buffer, level): 2 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 175)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first stage, second stage, clippers, tone, presence
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

### run_low

`static void run_low(float *x, int n)`  (line 183)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: buffer, level
- **touches**: x, S
- **fails**: never
- calls: run3

## circuits/gen/mos_drive.c

### design

`static void design(const float *p, int full)`  (line 71)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 154)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (buffer, clipping stage): 3 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 162)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (tone control and recovery stage): 6 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 170)

- **needs**: n samples in volts, at its own rate (RT2); c part 3 by design()
- **gives**: part 3 (level and output buffer): 0 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 178)

- **needs**: n samples in volts at the base rate
- **gives**: buffer, clipping stage, tone control and recovery stage, level and output buffer, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1, run2

## circuits/gen/octave_up.c

### design

`static void design(const float *p, int full)`  (line 63)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 160)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (PNP and Darlington amplifier, Tone): 6 capacitors, 7 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 168)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (phase splitter, two diodes, Volume): 2 capacitors, 5 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 176)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (output follower): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 184)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: PNP and Darlington amplifier, Tone, phase splitter, two diodes, Volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

### run_low

`static void run_low(float *x, int n)`  (line 191)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: output follower
- **touches**: x, S
- **fails**: never
- calls: run2

## circuits/gen/one_boost.c

### design

`static void design(const float *p, int full)`  (line 49)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 93)

- **needs**: n samples in volts at 176.4 kHz; c part 1 by design()
- **gives**: part 1 (the transistor): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 101)

- **needs**: n samples in volts at 176.4 kHz
- **gives**: the transistor
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/one_trans.c

### design

`static void design(const float *p, int full)`  (line 50)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: the one circuit part of One transistor, two sets of diodes worked out from the part values of the version chosen of 3 and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 100)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the transistor and the diodes): 4 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 108)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: One transistor, two sets of diodes: the transistor and the diodes
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/parked_fuzz.c

### design

`static void design(const float *p, int full)`  (line 57)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: Kevin Shields's "Sometimes") worked out from the part values and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 120)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (buffer, resonant filter): 3 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 128)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (Distortion, op-amp with diodes, Output): 0 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 136)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: Kevin Shields's "Sometimes"): buffer, resonant filter, Distortion, op-amp with diodes, Output
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/peak_filter.c

### design

`static void design(const float *p, int full)`  (line 63)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, k_par, net_begin, net_cap, net_fet, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 131)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (JFET follower, state-variable filter): 7 capacitors, 5 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 139)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (Gain, Volume): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 147)

- **needs**: n samples in volts at the base rate
- **gives**: JFET follower, state-variable filter, Gain, Volume, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1

## circuits/gen/percussive.c

### design

`static void design(const float *p, int full)`  (line 51)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 102)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the whole pedal): 6 capacitors, 6 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 110)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: the whole pedal
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/phase.c

### design

`static void design(const float *p, int full)`  (line 52)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_bjta, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 138)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input, mixer and output; IN is the sum of dry and wet; and the oscillator and the four stages with their FETs, each solved exactly
- **touches**: x, S, X
- **fails**: a state that makes no sense begins at rest
- calls: fsqrt

## circuits/gen/plug_fuzz.c

### design

`static void design(const float *p, int full)`  (line 50)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 98)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the whole pedal): 4 capacitors, 5 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 106)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: the whole pedal
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/range_wah.c

### design

`static void design(const float *p, int full)`  (line 46)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: the one circuit part of A wah with six ranges, a pot for its sharpness and a boost behind it. Position 0 is the heel, 100 the toe. On  worked out from the part values of the version chosen of 2 and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: dsp_bits, k_alog, k_ifgt, k_lin, net_begin, net_bjta, net_cap, net_finish, net_in, net_ind, net_rail, net_res, net_turn

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 109)

- **needs**: n samples in volts at 44.1 kHz; c part 1 by design()
- **gives**: part 1 (wah): 7 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 117)

- **needs**: n samples in volts at 44.1 kHz
- **gives**: A wah with six ranges, a pot for its sharpness and a boost behind it. Position 0 is the heel, 100 the toe. On : wah
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/raw_dist.c

### design

`static void design(const float *p, int full)`  (line 49)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_max, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 103)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (op-amp stage): 4 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 111)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (diodes, output pot): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 119)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: op-amp stage, diodes, output pot
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/round_drive.c

### design

`static void design(const float *p, int full)`  (line 67)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_fet, net_finish, net_in, net_jsat, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 198)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (buffers, input filter): 5 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 206)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (discrete op-amp with diodes): 2 capacitors, 5 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 214)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (JFET stage): 5 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 222)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (recovery): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run4

`static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)`  (line 230)

- **needs**: n samples in volts at 88.2 kHz; c part 5 by design()
- **gives**: part 5 (fixed equaliser): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run5

`static __attribute__((noinline)) void run5(net_t *restrict c, float *restrict x, int n)`  (line 238)

- **needs**: n samples in volts at 88.2 kHz; c part 6 by design()
- **gives**: part 6 (tone, level, buffer): 2 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 246)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: buffers, input filter, discrete op-amp with diodes, JFET stage, recovery, fixed equaliser, tone, level, buffer
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2, run3, run4, run5

## circuits/gen/simple_fuzz.c

### design

`static void design(const float *p, int full)`  (line 49)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: the one circuit part of A fuzz with one transistor and one diode. The transistor runs into both ends of its battery; the diode behind  worked out from the part values of the version chosen of 2 and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 96)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the transistor and its diode): 3 capacitors, 5 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 104)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: A fuzz with one transistor and one diode. The transistor runs into both ends of its battery; the diode behind : the transistor and its diode
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/singing_fuzz.c

### design

`static void design(const float *p, int full)`  (line 60)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 144)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first transistor): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 152)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (op-amp, diodes, tone): 5 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 160)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (second transistor, Volume): 1 capacitor, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 168)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first transistor, op-amp, diodes, tone, second transistor, Volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/six_bass.c

### design

`static void design(const float *p, int full)`  (line 72)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: the 4 circuit parts of Acoustic Control Corporation 360 (1967), the preamplifier of Jaco Pastorius and John Paul Jones worked out from the part values of the version chosen of 2 and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_ifgt, k_lin, k_max, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_ind, net_opamp, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 190)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (fuzz: two transistors, Attack between them, Fuzz Vol): 8 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 198)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (Volume, first amplifier): 2 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 206)

- **needs**: n samples in volts, at its own rate (RT2); c part 3 by design()
- **gives**: part 3 (second amplifier, Treble, Bass): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 214)

- **needs**: n samples in volts, at its own rate (RT3); c part 4 by design()
- **gives**: part 4 (third amplifier with coil and Effect): 5 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 222)

- **needs**: n samples in volts at the base rate
- **gives**: Acoustic Control Corporation 360 (1967), the preamplifier of Jaco Pastorius and John Paul Jones: fuzz: two transistors, Attack between them, Fuzz Vol, Volume, first amplifier, second amplifier, Treble, Bass, third amplifier with coil and Effect, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1, run2, run3

## circuits/gen/small_brit.c

### design

`static void design(const float *p, int full)`  (line 51)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: the 3 circuit parts of A small early British-style amp made of three JFETs worked out from the part values and the knobs; charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, net_begin, net_cap, net_dio, net_fet, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 132)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first JFET, Volume and Tone): 5 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 140)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second JFET): 2 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 148)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (third JFET in the place of the output valves, speaker, Master): 5 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 156)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: A small early British-style amp made of three JFETs: first JFET, Volume and Tone, second JFET, third JFET in the place of the output valves, speaker, Master
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/soft_clip.c

### design

`static void design(const float *p, int full)`  (line 53)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 120)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (preamplifier): 2 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 128)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (long-tailed pair and tone control): 4 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 136)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: preamplifier, long-tailed pair and tone control
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/soft_comp.c

### design

`static void design(const float *p, int full)`  (line 54)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: fsqrt, k_alog, k_max, net_begin, net_cap, net_dio, net_fet, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 111)

- **needs**: n samples in volts at 44.1 kHz; c part 1 by design()
- **gives**: part 1 (JFET divider, op-amp, rectifier): 7 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 119)

- **needs**: n samples in volts at 44.1 kHz
- **gives**: JFET divider, op-amp, rectifier
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/sparkle.c

### design

`static void design(const float *p, int full)`  (line 49)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_cap, net_dio, net_finish, net_in, net_opamp, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 125)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: high-pass, diode, their sum, low-pass for the leveler; and the voltage controlled amplifier of the highs, whose control falls when they get loud
- **touches**: x, S, X
- **fails**: a state that makes no sense begins at rest
- calls: nothing of ours

## circuits/gen/squash.c

### design

`static void design(const float *p, int full)`  (line 48)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_bjta, net_cap, net_dio, net_finish, net_in, net_opamp, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 160)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input buffer and both amplifier inputs; out: their difference, detector on the emitter side; out: its collector current, detector on the collector side, output; and the transconductance amplifier, and the detector that charges the capacitor its gain hangs on
- **touches**: x, S, X
- **fails**: a state that makes no sense is answered with 1e30, on which the frame begins anew
- calls: ftanh

## circuits/gen/studio_pre.c

### design

`static void design(const float *p, int full)`  (line 48)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 104)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (transistor and op-amp, tone controls, Level): 8 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 112)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: transistor and op-amp, tone controls, Level
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/sustain.c

### design

`static void design(const float *p, int full)`  (line 48)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_min, net_begin, net_bjta, net_cap, net_dio, net_finish, net_in, net_opamp, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 154)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input, behind the amplifier chip, detector, one half of the wave; out: its collector current, detector, the other half, Tone, Level; and the voltage controlled amplifier and the detector's capacitor
- **touches**: x, S, X
- **fails**: a state that makes no sense is answered with 1e30, on which the frame begins anew
- calls: nothing of ours

## circuits/gen/swarm_fuzz.c

### design

`static void design(const float *p, int full)`  (line 51)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 151)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (three transistors): 12 capacitors, 6 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 159)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (tone network or the boost's way out): 5 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 167)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: three transistors, tone network or the boost's way out
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/sweet_drive.c

### design

`static void design(const float *p, int full)`  (line 60)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_cap, net_dio, net_fet, net_finish, net_in, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 134)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (op-amp stage with both clippers): 7 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 142)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (JFET stage and volume): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 150)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: op-amp stage with both clippers, JFET stage and volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/switch_oct.c

### design

`static void design(const float *p, int full)`  (line 71)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_ifgt, k_lin, k_par, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 172)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (preamplifier, rectifier, Sustain): 8 capacitors, 7 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 180)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (clipping stage and tone control): 6 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 188)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (output stage): 2 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 196)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: preamplifier, rectifier, Sustain, clipping stage and tone control
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

### run_low

`static void run_low(float *x, int n)`  (line 203)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: output stage
- **touches**: x, S
- **fails**: never
- calls: run2

## circuits/gen/tape_pre.c

### design

`static void design(const float *p, int full)`  (line 48)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_ifgt, k_lin, k_par, net_begin, net_cap, net_fet, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 105)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first stage, Volume): 6 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 113)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second stage): 1 capacitor, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 121)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first stage, Volume, second stage
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/thin_fuzz.c

### design

`static void design(const float *p, int full)`  (line 49)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 103)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (two transistors, Fuzz, filter): 8 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 111)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: two transistors, Fuzz, filter
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/three_mode.c

### design

`static void design(const float *p, int full)`  (line 60)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_max, net_begin, net_bjta, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 138)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (buffer, clipping stage, tone stage): 7 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 146)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (volume and output buffer): 2 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 154)

- **needs**: n samples in volts at the base rate
- **gives**: buffer, clipping stage, tone stage, volume and output buffer, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1

## circuits/gen/three_mos.c

### design

`static void design(const float *p, int full)`  (line 55)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_par, net_begin, net_cap, net_fet, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 131)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first MOSFET): 1 capacitor, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 139)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second MOSFET): 3 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 147)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (third MOSFET, tone, filter, volume): 6 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 155)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first MOSFET, second MOSFET, third MOSFET, tone, filter, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/tight_gain.c

### design

`static void design(const float *p, int full)`  (line 55)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 154)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (input stage): 2 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 162)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (Tight, first clipping stage): 3 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 170)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (second clipping stage): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run3

`static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)`  (line 178)

- **needs**: n samples in volts at 88.2 kHz; c part 4 by design()
- **gives**: part 4 (tone control, volume, output): 6 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 186)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input stage, Tight, first clipping stage, second clipping stage, tone control, volume, output
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2, run3

## circuits/gen/trafo_octave.c

### design

`static void design(const float *p, int full)`  (line 60)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_ind, net_opamp, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 134)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (three transistors into the transformer): 7 capacitors, 5 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 142)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (transformer halves, two diodes, Volume): 0 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 150)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: three transistors into the transformer, transformer halves, two diodes, Volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/trem.c

### ldr

`static float ldr(float i)`  (line 48)

- **needs**: i the lamp's current in mA
- **gives**: the photocell's resistance in kOhm
- **touches**: nothing
- **fails**: a current below its least counts as that
- calls: nothing of ours

### led_i

`static float led_i(float v)`  (line 49)

- **needs**: v the oscillator
- **gives**: the lamp's current in mA
- **touches**: nothing
- **fails**: never below .005
- calls: nothing of ours

### design

`static void design(const float *p, int full)`  (line 59)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, k_powm, net_begin, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 135)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: buffer, first op-amp; and the oscillator, lamp and photocell
- **touches**: x, S, X
- **fails**: a state that makes no sense begins at rest
- calls: ldr, led_i

### run_low

`static void run_low(float *x, int n)`  (line 162)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: output
- **touches**: x, S
- **fails**: never
- calls: nothing of ours

## circuits/gen/true_drive.c

### design

`static void design(const float *p, int full)`  (line 48)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_cap, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 103)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (the whole pedal): 6 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 111)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: the whole pedal
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/tube_stage.c

### design

`static void design(const float *p, int full)`  (line 58)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, net_begin, net_cap, net_dio, net_fet, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 145)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (buffer and gain op-amp): 3 capacitors, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 153)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (first half of the tube): 2 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 161)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (second half of the tube, tone controls, Level): 5 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 169)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: buffer and gain op-amp, first half of the tube, second half of the tube, tone controls, Level
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1, run2

## circuits/gen/turbo_drive.c

### design

`static void design(const float *p, int full)`  (line 56)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_min, net_begin, net_bjta, net_bjtc, net_cap, net_finish, net_in, net_jsat, net_opamp, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 166)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (first discrete op-amp): 4 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 174)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (second discrete op-amp): 5 capacitors, 4 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 182)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (Tone, recovery stage, Level, buffer): 5 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 190)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: first discrete op-amp, second discrete op-amp
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

### run_low

`static void run_low(float *x, int n)`  (line 197)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: Tone, recovery stage, Level, buffer
- **touches**: x, S
- **fails**: never
- calls: run2

## circuits/gen/twin_boost.c

### design

`static void design(const float *p, int full)`  (line 64)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, net_begin, net_cap, net_fet, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 115)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (first MOSFET): 1 capacitor, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 123)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (second MOSFET, volume): 2 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 131)

- **needs**: n samples in volts at the base rate
- **gives**: first MOSFET, second MOSFET, volume, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1

## circuits/gen/twin_filter.c

### rest

`static void rest(peak_t *f)`  (line 42)

- **needs**: f a filter
- **gives**: it is still, its resistance where Y has it
- **touches**: f
- **fails**: never
- calls: nothing of ours

### peak

`static float peak(peak_t *restrict f, float in, float g, float gx)`  (line 49)

- **needs**: g its two resistors now, gx what lies beside them; Y
- **gives**: a sample through one of the two sharp filters, solved exactly, held at the op-amp's limits
- **touches**: f
- **fails**: never
- calls: nothing of ours

### design

`static void design(const float *p, int full)`  (line 79)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_par, net_begin, net_cap, net_dio, net_finish, net_in, net_res, rest

### run

`static void run(float *x, int n)`  (line 152)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input, output; and the envelope and the two filters it moves, between the stages
- **touches**: x, S, X
- **fails**: a state that makes no sense begins at rest
- calls: peak, rest

## circuits/gen/vibe.c

### light

`static __attribute__((noinline)) void light(float b)`  (line 49)

- **needs**: b the light, 0 or more
- **gives**: each stage's conductance behind its photocell and what follows from it
- **touches**: X.y, X.p, X.a, X.n
- **fails**: a light below its least counts as that
- calls: nothing of ours

### design

`static void design(const float *p, int full)`  (line 70)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_lin, k_par, k_pw153, light, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 170)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: preamplifier, the last transistor without its saturation, which made the solver work ten times as long; out: its emitter output; and the oscillator, the lamp, the photocells and the four stages they move
- **touches**: x, S, X
- **fails**: a state that makes no sense begins at rest
- calls: cmin, dsp_sincos, light

### run_low

`static void run_low(float *x, int n)`  (line 216)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: output pot
- **touches**: x, S
- **fails**: never
- calls: nothing of ours

## circuits/gen/vibrato.c

### sine

`INL float sine(float x)`  (line 53)

- **needs**: x 0 to 1 in turns
- **gives**: its sine
- **touches**: nothing
- **fails**: never
- calls: dsp_sincos

### design

`static void design(const float *p, int full)`  (line 66)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch, Y, X
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: fsqrt, k_alog, k_lin, k_max, k_par, net_begin, net_bjta, net_cap, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run

`static void run(float *x, int n)`  (line 187)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input and pre-emphasis, filter in front of the delay chip, first filter behind it, second filter, de-emphasis, output; and the oscillator, its Rise Time and the delay chip as a line
- **touches**: x, S, X, line, asleep
- **fails**: a state that makes no sense begins at rest
- calls: dsp_finite, ftanh, sine

## circuits/gen/vocal_drive.c

### design

`static void design(const float *p, int full)`  (line 50)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_lin, k_max, k_par, net_begin, net_cap, net_dio, net_finish, net_in, net_opamp, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 102)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (gain stage): 3 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 110)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (tone and volume): 2 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 118)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: gain stage, tone and volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/vocal_wah.c

### design

`static void design(const float *p, int full)`  (line 47)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: dsp_bits, k_alog, k_lin, net_begin, net_bjta, net_cap, net_finish, net_in, net_ind, net_rail, net_res, net_turn

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 111)

- **needs**: n samples in volts at 44.1 kHz; c part 1 by design()
- **gives**: part 1 (filter): 6 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 119)

- **needs**: n samples in volts at 44.1 kHz
- **gives**: filter
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/vowel_drive.c

### design

`static void design(const float *p, int full)`  (line 73)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_max, k_rlog, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_fet, net_finish, net_in, net_opsat, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 153)

- **needs**: n samples in volts, at its own rate (RT0); c part 1 by design()
- **gives**: part 1 (JFET follower, resonant filter, Distortion): 6 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 161)

- **needs**: n samples in volts, at its own rate (RT1); c part 2 by design()
- **gives**: part 2 (op-amp, diodes, Volume): 2 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 169)

- **needs**: n samples in volts, at its own rate (RT2); c part 3 by design()
- **gives**: part 3 (output transistor): 1 capacitor, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 177)

- **needs**: n samples in volts at the base rate
- **gives**: JFET follower, resonant filter, Distortion, op-amp, diodes, Volume, output transistor, each part at the rate it needs
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: rate, run0, run1, run2

## circuits/gen/wah.c

### design

`static void design(const float *p, int full)`  (line 45)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: dsp_bits, k_alog, k_lin, net_begin, net_bjta, net_cap, net_finish, net_in, net_ind, net_opamp, net_rail, net_res, net_turn

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 111)

- **needs**: n samples in volts at 44.1 kHz; c part 1 by design()
- **gives**: part 1 (filter): 7 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 119)

- **needs**: n samples in volts at 44.1 kHz
- **gives**: filter
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0

## circuits/gen/wall_fuzz.c

### design

`static void design(const float *p, int full)`  (line 57)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, k_lin, k_max, k_par, net_begin, net_cap, net_dio, net_finish, net_in, net_opsat, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 141)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (input op-amp, filter, gain op-amp, Sustain): 6 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 149)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (diode op-amp): 2 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 157)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (tone control, Volume): 4 capacitors, all linear, no loop
- **touches**: x, c's states
- **fails**: never
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 165)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: input op-amp, filter, gain op-amp, Sustain, diode op-amp
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

### run_low

`static void run_low(float *x, int n)`  (line 172)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: tone control, Volume
- **touches**: x, S
- **fails**: never
- calls: run2

## circuits/gen/warm_boost.c

### design

`static void design(const float *p, int full)`  (line 52)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_alog, k_ifgt, net_begin, net_bjta, net_cap, net_fet, net_finish, net_in, net_rail, net_res

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 103)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (JFET stage): 4 capacitors, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 111)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (follower, volume): 1 capacitor, 1 curve (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 119)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: JFET stage, follower, volume
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

## circuits/gen/wide_fuzz.c

### design

`static void design(const float *p, int full)`  (line 68)

- **needs**: p the live knobs, full 1: all states from rest
- **gives**: charges are kept when a knob moves, another version begins at rest
- **touches**: S, the solver's scratch
- **fails**: every knob is held within its range, a part at 0 stays as built
- calls: k_ifgt, k_lin, net_begin, net_bjta, net_bjtc, net_cap, net_dio, net_finish, net_in, net_rail, net_res, net_short

### run0

`static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)`  (line 174)

- **needs**: n samples in volts at 88.2 kHz; c part 1 by design()
- **gives**: part 1 (preamplifier): 4 capacitors, 3 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run1

`static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)`  (line 182)

- **needs**: n samples in volts at 88.2 kHz; c part 2 by design()
- **gives**: part 2 (phase splitter, octave pair, clippers, tone switch): 10 capacitors, 7 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run2

`static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)`  (line 190)

- **needs**: n samples in volts at 88.2 kHz; c part 3 by design()
- **gives**: part 3 (output stage): 1 capacitor, 2 curves (transistor junctions, diodes, limits) solved by Newton for each sample
- **touches**: x, c's states
- **fails**: the solver's steps are bounded for the block (net_left); what is no number is found by the frame
- calls: net_fstep

### run

`static void run(float *x, int n)`  (line 198)

- **needs**: n samples in volts at 88.2 kHz
- **gives**: preamplifier, phase splitter, octave pair, clippers, tone switch
- **touches**: x, S, the block's allowance of solver steps
- **fails**: the frame (sdk/pedal.h) finds what is no number and begins anew
- calls: run0, run1

### run_low

`static void run_low(float *x, int n)`  (line 205)

- **needs**: n samples at the base rate, behind the oversampled part
- **gives**: output stage
- **touches**: x, S
- **fails**: never
- calls: run2
