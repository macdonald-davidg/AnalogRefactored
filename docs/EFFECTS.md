# Effects

Every effect, amplifier voice and cabinet of this build: what it is, its knobs, how it was made. **219 effects, 51 amplifier voices, 70 cabinets, 13 captures.** Written by `python -m build docs` from `data/`; do not edit by hand.

All names are our own descriptions of a kind of sound. They do not say that a sound is, or equals, any product, and there is no connection with any company or person. See [NOTICES](../NOTICES.md). What a sound was inspired by, in general words: [HINTS](HINTS.md).

## How to read it

| Word | Means |
|---|---|
| circuit model | the program calculates how an analog circuit of this kind behaves, part by part, from publicly available technical information and our own analysis |
| after a classic design | our own program for a well-known kind of device |
| own design | our own method, without a particular device in mind |
| learned from recordings | a small neural network that has learned from recordings: of the author's own amplifiers, or of others whose makers allow it, see the notices |
| load | usual share of the pedal's processor |
| parts | knobs that change a part of the circuit; at 0 they rest and the part is as built |

## PRE: boosters, compressors, pitch, special

### 12-String

*Twelve-string simulation. Own design. Load about 15 %.*

Adds the second set of strings a twelve-string has: octaves on the low ones, doubles on the high ones, plucked a moment later and never quite in tune. Works on chords, best clean.

| Knob | Range | What it does |
|---|---|---|
| Octave | 0 to 100 | The octave: on, or how strong. |
| Unison | 0 to 100 | The second strings at the same pitch. |
| Detune | 0 to 100 | How far the voices are out of tune with each other. |
| Pluck | 0 to 25 | How much later the second strings are plucked. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Twelve strings; Loose old strings; Nashville tuning.

### 3-Band

*Three-band compressor. Own design. Load about 4 %.*

Compresses lows, mids and highs separately, so a boomy low string no longer ducks the rest. The three levels double as a tone control. Good on bass.

| Knob | Range | What it does |
|---|---|---|
| Low | 0 to 100 | The lows. |
| Mid | 0 to 100 | The mids. |
| High | 0 to 100 | The highs. |
| Split 1 | 60 to 600 | Where the lows end. |
| Split 2 | 700 to 6000 | Where the highs begin. |
| Ratio | 1 to 20 | How firmly it holds the level back. |
| Attack ms | 0.2 to 100 | How quickly it reacts, in milliseconds. Slow lets the pick through. |
| Release | 20 to 2000 | How quickly it lets go. |
| Low Lvl | 0 to 100 | Loudness of the lows after compression. |
| Mid Lvl | 0 to 100 | Loudness of the mids after compression. |
| High Lvl | 0 to 100 | Loudness of the highs after compression. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Even bass; Firm lows; Bright and even.

### Acoustic

*Acoustic guitar simulation. After a classic design. Load about 2 %.*

Makes a clean electric guitar sound like an acoustic: three body resonances below, pick and string shimmer above, in four modes. Use it without amp and cabinet, best with a single coil.

| Knob | Range | What it does |
|---|---|---|
| Body | 0 to 100 | How full the low mids are. |
| Top | 0 to 100 | The bright string sound. |
| Mode | Standard, Jumbo, Enhanced, Piezo | Which way it works. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Dreadnought; Jumbo; Strummer; Piezo stage guitar.

### Acoustic Pre

*For a real acoustic guitar. Own design. Load about 2 %.*

For an acoustic guitar with a pickup under the bridge. Body gives back the wood, Quack takes out the hardness, Air adds what a microphone would hear, and a narrow Notch stops feedback. Switch amplifier and cabinet off.

| Knob | Range | What it does |
|---|---|---|
| Body | 0 to 100 | The wood of the guitar, which a pickup under the bridge does not hear. |
| Size | Small, Middle, Large | The box: small, middle or large. |
| Quack | 0 to 100 | Takes out the hardness of the pickup, most of it when you strum hard. |
| Air | 0 to 100 | The top and the first echoes, as a microphone would hear them. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |
| Comp | 0 to 100 | How hard the first stage is squeezed. |
| Notch Hz | 50 to 500 | Where the narrow cut sits: turn until the howl stops. |
| Notch dB | -30 to 0 | How deep the narrow cut is; 0 is off. |
| Low Cut | 20 to 250 | Takes lows out of the effect. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Fingerpicking; Strumming; Just cleaned; Loud stage.

### Bass Comp

*Compressor that hears the lows. Own design. Load about 1 %.*

Evens out a bass by loudness, not by peaks: every string comes out equally strong and the start of a note stays. Punch lets the attack through, Hear sets how little the highs count.

| Knob | Range | What it does |
|---|---|---|
| Comp | 0 to 100 | How hard the first stage is squeezed. |
| Ratio | 1 to 20 | How firmly it holds the level back. |
| Attack | 1 to 200 | How quickly it reacts to a new note. |
| Release | 50 to 2000 | How quickly it lets go. |
| Punch | 0 to 100 | How much of a note's start comes through untouched. |
| Hear | 0 to 100 | How little the highs count for the compressor. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Even; Firm; Slap; Always on.

### Bass Pre

*Clean bass preamp, tuned mids. Own design. Load about 2 %.*

A clean bass preamp with mids you can tune. Clear stays clean, Tube is warm, Iron is a transformer that swells in the lows. Shape draws the usual curve at one stroke.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Bass | 0 to 100 | The lows. |
| Mid | 0 to 100 | The mids. |
| Mid Hz | 150 to 2000 | Where the mids knob works. |
| Treble | 0 to 100 | The highs. |
| Shape | 0 to 100 | Lows up, low mids down, a little top, at one stroke. |
| Model | Clear, Tube, Iron | Which of the models inside. |
| Low Cut | 20 to 150 | Takes lows out of the effect. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Clean and full; Warm tube; Iron lows; Scooped; Growl.

### Belt Pre

*FET preamp, Bass and Treble. Circuit model. Load about 5 %.*

A gentle lift with Bass and Treble that opens up single coils. Leave it on all the time or use it for solos.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |
| Cut | Off, On | Takes highs away. |

Parts: In nF, Gain k, Cut nF, Bass nF, Treble nF, Supply V.

Starting points: Always on; Low cut for humbuckers; Warm and full.

### Big Clean

*Two-stage clean booster. Circuit model. Load about 6 %.*

A clean booster with two transistor stages on a doubled supply. With Boost on it gets fatter and begins to push back.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Boost | Off, On | How much it lifts the signal. |

Parts: In nF, Link nF, Drain k, Source ohm, Dark nF, Cut-off V, Pickup k, Supply V.

Starting points: Clean and bigger; Push the amp; Boost pulled, thicker.

### Bus Comp

*Console-style compressor. After a classic design. Load about 2 %.*

The kind of compressor that glues a mix: a few dB of hold over the whole sound. Works well behind the amp too, since both sides share one gain. Attack and Release move in fixed steps.

| Knob | Range | What it does |
|---|---|---|
| Thresh | -60 to 0 | The level at which it starts to act. |
| Ratio | 2:1, 4:1, 10:1 | How firmly it holds the level back. |
| Attack | 0.1 ms, 0.3 ms, 1 ms, 3 ms, 10 ms, 30 ms | How quickly it reacts to a new note. |
| Release | 0.1 s, 0.3 s, 0.6 s, 1.2 s, Auto | How quickly it lets go. |
| Makeup | 0 to 24 | Brings the level back up. |
| SC Cut | 20 to 500 | Keeps low notes from triggering it: against pumping. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |

Starting points: Glue; Punch; Parallel.

### Chord Shift

*Tuning, capo, chord bends. Own design. Load about 1 %.*

Whole chords in another tuning or with a capo, up to an octave either way. A second voice can sound beside the first, and an expression pedal on Pedal bends the whole chord. The less it shifts, the cleaner; put it first.

| Knob | Range | What it does |
|---|---|---|
| Shift | -12 to 12 | Half tones up or down, for whole chords. |
| Fine | -50 to 50 | Small steps of pitch. |
| Voice 2 | -24 to 24 | Half tones between the chord and a second voice. |
| Level 2 | 0 to 50 | The second voice; at zero it is off and costs nothing. |
| Pedal | 0 to 100 | For the expression pedal: bends from Shift towards Toe. |
| Toe | -24 to 24 | How many half tones the pedal adds at its end. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Drop two; Half a step down; Baritone, a fourth down; Capo 3; Octave below, too; Fifth above; Pedal bends a tone.

### Clarity

*Sets lows and highs apart. After a classic design. Load about 1 %.*

Takes the blanket off the speaker: lows, middle and highs leave it slightly apart in time, Contour lifts the lows, Process the highs. A finishing touch after the amp or on a dull guitar.

| Knob | Range | What it does |
|---|---|---|
| Process | 0 to 100 | How much of the highs comes back into the mix. |
| Contour | 0 to 100 | How much the lows are lifted. |
| Midrange | 0 to 100 | How much of the middle comes back into the mix; 50 is neutral. |
| High Freq | 10 kHz, 7.3 kHz, 5.1 kHz | Where Process begins. |
| Low Freq | 105 Hz, 74 Hz, 50 Hz | Where Contour ends. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Off the blanket; Bright; Deep.

### Clean Boost

*One-knob booster. Circuit model. Load about 2 %.*

One knob, up to 26 dB, no color. For more level or to push the next pedal harder without changing its tone.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |

Parts: Range k, Least k, In nF, Bass uF, Treble pF, Source k, Supply V.

Starting points: Always on, small lift; Solo boost; Hit the amp.

### FET Comp

*Fast studio limiter with a FET. After a classic design. Load about 2 %.*

A studio limiter that grabs very fast: snappy funk, even slide, and with "All in" an explosive, pumping sound. Input sets how much it works, Output makes up the level.

| Knob | Range | What it does |
|---|---|---|
| Input | 0 to 100 | How hard the amp's input is hit. |
| Output | 0 to 100 | Loudness at the end of this effect. |
| Attack us | 20 to 2000 | How quickly it reacts, in microseconds. Slow lets the pick through. |
| Release | 50 to 1500 | How quickly it lets go. |
| Ratio | 4:1, 8:1, 12:1, 20:1, All in | How firmly it holds the level back. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| SC Cut | 20 to 500 | Keeps low notes from triggering it: against pumping. |
| Color | 0 to 100 | What the tubes or transistors add. |

Starting points: Even picking; Funk; Squashed room; Parallel, keeps the attack.

### Gem

*Gentle optical compressor. After a classic design. Load about 2 %.*

The gentle optical compressor of the 2000s: notes even out and bloom without a squash, and a tilt knob leans the tone to dark or bright. Fine left on all the time. A bass version is inside.

| Knob | Range | What it does |
|---|---|---|
| Comp | 0 to 100 | How much it squeezes, and makes up for it at once. |
| EQ | 0 to 100 | Leans the sound: dark to the left, bright to the right, flat in the middle. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Pitch | 890 Hz, 600 (bass 250), 445 Hz | The middle around which EQ leans. |
| Version | Guitar, Bass | Which build of the pedal: changes all its parts at once. |
| Hi Cut | 0 to 1 | Takes noise off the top, for drives behind it. |
| Blend | 0 to 100 | Lets the untouched note through beside it. |

Starting points: Always on; Country squeeze; Dark and even; Bass guitar.

### Octave

*Octaves below single notes. After a classic design. Load about 2 %.*

Octaves below single notes, one or two down, with the slightly synthetic growl and the glitches that belong to this kind of pedal. Play one note at a time; Track adapts it to low strings or solos.

| Knob | Range | What it does |
|---|---|---|
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Oct -1 | 0 to 100 | How loud this octave is. |
| Oct -2 | 0 to 100 | How loud this octave is. |
| Oct +1 | 0 to 100 | How loud this octave is. |
| Track | 80 to 1400 | Adapts it to low or high notes. |
| Tone | 100 to 5000 | Darker to the left, brighter to the right. |
| Gate dB | -90 to -20 | Below this level it falls silent. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Classic one down; Two down; Synth bass; Octave up.

### One Boost

*One-transistor booster. Circuit model. Load about 7 %.*

One transistor and a few parts: loud and slightly gritty. High lifts only the highs, Low the lows.

| Knob | Range | What it does |
|---|---|---|
| Boost | 0 to 100 | How much it lifts the signal. |
| Version | Full, Treble, Low | Which build of the pedal: changes all its parts at once. |

Parts: In nF, Out nF, Emitter R, Bias k, Base nF, Dark nF, Source k, hFE, Supply V.

Starting points: Always on; Into the amp; Treble lift; Low, for bass.

### Opto

*Optical leveler. After a classic design. Load about 3 %.*

A slow, soft leveler with a lamp and a photocell. It evens out clean chords and arpeggios without being heard. Tilt darkens or brightens around 700 Hz.

| Knob | Range | What it does |
|---|---|---|
| Squash | 0 to 100 | How much it evens out. |
| Gain | 0 to 100 | Makes up the loudness that the leveler takes away. |
| Limit | 0 to 100 | Makes it firmer, up to limiting. |
| Emphasis | 0 to 100 | Lets it listen to the highs more than to the lows. |
| Tilt | -50 to 50 | Left darker, right brighter. |
| Speed | 25 to 400 | How fast it moves. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Color | 0 to 100 | What the tubes or transistors add. |

Starting points: Always on; Long sustain; Bright cleans; Parallel.

### Organ

*Drawbar organ, chords too. Own design. Load about 22 %.*

Turns the guitar into a drawbar organ, chords and all. Each drawbar is one pipe length. Put Rotary behind it.

| Knob | Range | What it does |
|---|---|---|
| 16' | 0 to 100 | The drawbar one octave below. |
| 5 1/3' | 0 to 100 | The drawbar a fifth above. |
| 8' | 0 to 100 | The drawbar at your own pitch. |
| 4' | 0 to 100 | The drawbar one octave above. |
| 2 2/3' | 0 to 100 | The drawbar an octave and a fifth above. |
| 2' | 0 to 100 | The drawbar two octaves above. |
| Click | 0 to 100 | The key click of the organ. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Attack | 0 to 100 | How quickly it reacts to a new note. |
| Vib | Off, V1, V2, V3, C1, C2, C3 | The organ's own vibrato and chorus. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Full organ; Jazz, three drawbars; Church; Behind the guitar.

### Peak Filter

*Parked resonant filter. Circuit model. Load about 8 %.*

A resonant peak you park anywhere from 115 Hz to 1.1 kHz: a vocal, half-open wah lead sound. Put a drive behind it. High Gain is loud: turn Volume down.

| Knob | Range | What it does |
|---|---|---|
| Freq | 0 to 100 | Where the peak sits, from about 115 Hz to 1.1 kHz. |
| Sharp | 0 to 100 | How narrow the peak is. Up: more vocal, like a parked wah. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

Parts: In nF, Range nF, Wide k, Narrow k, Bass uF, Supply V.

Starting points: Parked lead; Wide mid boost; Low growl; Nasal, very sharp.

### Pick Shape

*Attack and sustain by hand. Own design. Load about 1 %.*

Changes how a note begins and how it rings, at any loudness: there is no threshold. Pick makes the attack jump out or rounds it off, Sustain lifts the ringing or cuts it short. Split leaves the lows of a bass alone.

| Knob | Range | What it does |
|---|---|---|
| Pick | -100 to 100 | Above zero the attack jumps out, below zero it is rounded off. |
| Sustain | -100 to 100 | Above zero the ringing is lifted, below zero it is cut short. |
| Speed | 1 to 100 | How long the attack lasts for the pedal. |
| Length | 50 to 2000 | How long the ringing is followed. |
| Split | 20 to 1000 | Lows below this are left alone; all the way down: everything is shaped. |
| Clip | 0 to 100 | Which clippers work, on both halves of the wave. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Snap; Soft fingers; Longer notes; Short and dry; Slap bass.

### Pickup

*Changes the type of pickup. Own design. Load about 0 %.*

Turns the pickup you have into another: a humbucker into a quacking single coil, a single coil into a vintage humbucker, and so on. Put it first and set From to what you play.

| Knob | Range | What it does |
|---|---|---|
| From | Single coil, Humbucker, Soap bar, Active | What you start from. |
| To | Single neck, Quack, Single bridge, Bright bridge, Soap bar, Vintage neck, Vintage bridge, Hot, Metal tube, Active | Where you want to end up. |
| Amount | 0 to 100 | How much of the effect. |
| Cable | 0 to 100 | The length of the guitar cable: longer is darker. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Humbucker to neck single; Humbucker to quack; Humbucker to bright bridge; Single to humbucker; Single to soap bar; Woman tone.

### Pitch

*Pitch bend with a pedal. Own design. Load about 2 %.*

Put Position on the expression pedal and bend from Heel to Toe, up to two octaves either way. At half Mix it plays a fixed harmony; with both ends at -2 it is a drop tuning. Best on single notes and power chords.

| Knob | Range | What it does |
|---|---|---|
| Position | 0 to 100 | The treadle. Assign it to the expression pedal. |
| Heel | -24 to 24 | Where the pedal starts, heel down. |
| Toe | -24 to 24 | Where the pedal ends, toe down. |
| Fine | -50 to 50 | Small steps of pitch. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Glide | 0 to 100 | How long it takes to slide to the next note. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Octave up pedal; Harmony, a fourth up; Drop two half tones; Detune.

### Poly

*Octaves for whole chords. Own design. Load about 18 %.*

Clean octaves up and down for whole chords, without tracking errors: twelve-string shimmer, organ pads, bass lines under a riff. Attack lets the octaves bloom.

| Knob | Range | What it does |
|---|---|---|
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Oct +1 | 0 to 100 | How loud this octave is. |
| Oct -1 | 0 to 100 | How loud this octave is. |
| Oct -2 | 0 to 100 | How loud this octave is. |
| Oct +2 | 0 to 100 | How loud this octave is. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Attack | 0 to 100 | How quickly it reacts to a new note. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Twelve-string; Organ; Bass player; Octave sparkle.

### Sitar

*Sitar with strings and drone. Own design. Load about 7 %.*

A buzzing bridge, strings that ring along in the key you set, and a drone below. Slides along one string on the bridge pickup sound best.

| Knob | Range | What it does |
|---|---|---|
| Key | 0 to 11 | The key of the song, or what the effect listens to. |
| Scale | 0 to 7 | The scale the notes are taken from. |
| Buzz | 0 to 100 | How much it buzzes. |
| Sympath | 0 to 100 | The strings that ring along by themselves. |
| Ring | 0 to 100 | How long it rings. |
| Drone | 0 to 100 | The strings that ring below. |
| Pace | 0.2 to 8 | How often the drone is plucked. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Sitar in D; With the drone; Buzz only.

### Soft Comp

*One-FET compressor. Circuit model. Load about 4 %.*

The soft, chewy compressor of 1970s country rock and slinky rhythm parts: one JFET turns loud notes down and lets them bloom back. It lifts quiet playing a lot. More Squeeze starts earlier; Release sets how slowly it lets go.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Squeeze | 0 to 100 | How early and how hard it compresses. |
| Version | Early, Later | Which build of the pedal: changes all its parts at once. |
| Diode | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Attack k, Release k, Input k, Gain k, In nF, Link nF, Hold uF, Linear nF, Cut-off V, Supply V.

Starting points: Always on, light; Slinky rhythm; Country rock slide; Later, more bloom.

### Sparkle

*Harmonic enhancer. Circuit model. Load about 6 %.*

Makes dull strings sparkle without turning up the hiss: only the first moment of each high note gets new overtones. Girth and Overhang hold up the lowest notes. Use a little.

| Knob | Range | What it does |
|---|---|---|
| Tune | 0 to 100 | Where the highs begin that the exciter works on. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Harmonics | Normal, High | How much of the overtones comes through. |
| Girth | 0 to 100 | How much of the held lowest notes is added. |
| Overhang | 0 to 100 | How hard the lowest notes are pressed together before they are added: more makes them ring longer. |
| Diode | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Hold nF, Tune nF, Bass nF.

Starting points: Air; Sparkle; Big bottom.

### Squash

*1970s sustainer. Circuit model. Load about 9 %.*

The squashy country and funk compressor: notes jump out, then hold. Bright is noisier and snappier, Smooth is rounder. Put it before drives.

| Knob | Range | What it does |
|---|---|---|
| Output | 0 to 100 | Loudness at the end of this effect. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Version | Bright, Smooth | Which build of the pedal: changes all its parts at once. |
| Tone | -50 to 50 | Tilts the sound: left darker, right brighter. |
| Release | -100 to 100 | How fast it lets go again: left quicker, right slower. |
| Dry | 0 to 100 | Mixes the untouched guitar in. |

Parts: Attack k, Treble pF, Hold uF, Load k, In nF, Detect nF, Supply V.

Starting points: Country squash; Gentle evening; Smooth, sustain for leads.

### Studio Pre

*High-headroom preamp. Circuit model. Load about 6 %.*

The studio-clean booster of the 1980s: huge headroom, up to 40 dB, with active Bass and Treble. For a pristine lift or to shape the guitar before the amp.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |

Parts: In nF, Loop k, Bass nF, Treble nF, Smooth pF, Supply V, hFE.

Starting points: Studio lift; Fat boost; Bright boost.

### Sustain

*Sustainer with a tone tilt. Circuit model. Load about 8 %.*

Evens notes out hard and clean, with a tilt for the treble. Attack sets how slowly it lets go, Sustain how far it lifts quiet notes. Blend keeps the pick when you squeeze hard.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Attack | 0 to 100 | How quickly it reacts to a new note. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |

Parts: Hold uF, Detect nF, Smooth nF, Tone nF, In nF.

Starting points: Even rhythm; Country snap; Long sustain; Always on, parallel.

### Swell

*Automatic volume swell. After a classic design. Load about 0 %.*

Fades every note in by itself, in two ways: like a violin bow or a volume pedal worked by foot. Lovely before a long delay or reverb.

| Knob | Range | What it does |
|---|---|---|
| Attack | 10 to 4000 | How quickly it reacts to a new note. |
| Sens | 0 to 100 | How easily your playing sets it off. |
| Curve | 0 to 100 | The shape of the way between the two ends. |
| Floor | -80 to 0 | What is left at the quietest point. |
| Hold | 20 to 1000 | On: keeps what is there. Made for a footswitch. |
| Release | 20 to 4000 | How quickly it lets go. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Model | Swell 1, Swell 2 | Which of the models inside. |
| Sync | 0 to 1 | Attack is a note value of the tempo. |

Starting points: Violin; Quick bloom; Slow pad; Softer pick only; Swell 2; Swell 2, stretched.

### Tape Pre

*Preamp of a 1970s tape echo. Circuit model. Load about 6 %.*

The transistor preamp of a 1970s tape echo, which many players left on for the sound alone: a little fatter, a little brighter, a small push. Good first in the chain as an always-on sweetener.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Fat | Full bass, Lean, Bright | More low end. |

Parts: In k, Roll pF, Source k, Drain k, Bypass uF, Source 2 k, Drain 2 k, Out k, Supply V.

Starting points: Always on; Leaner, for bright cleans; Push the amp.

### Treble Up

*1960s style treble booster. Circuit model. Load about 6 %.*

Treble booster in the manner of the 1960s: one germanium transistor that lifts the highs into an amp already on the edge, for singing, vocal leads. Version widens it to mids or full range. It wants the guitar straight into it; Pickup puts a guitar's coil in front when something else is.

| Knob | Range | What it does |
|---|---|---|
| Boost | 0 to 100 | How much it lifts the signal. |
| Version | Treble, Mid, Full, Silicon | Which build of the pedal: changes all its parts at once. |
| Guitar | 0 to 100 | The guitar's own volume knob, as the circuit feels it. |
| Pickup | Buffer, Single coil, Humbucker | Rebuilds a guitar's pickup in front, for circuits that react to it. Buffer is no pickup. |

Parts: In nF, Out nF, Emit k, Emit uF, Base k, hFE, Leak uA, C-B pF, Supply V, Load k.

Starting points: Treble push; Mid push; Full range; Silicon, sharp.

### Tube Limit

*Slow tube limiter. After a classic design. Load about 14 %.*

The slow, thick tube limiter of the big studios. It gets firmer by itself the more you push, is hard to overdo, and flatters clean guitar and bass. DC Thresh, a screw inside the original, makes the knee soft.

| Knob | Range | What it does |
|---|---|---|
| Input | 0 to 100 | How hard the amp's input is hit. |
| Output | 0 to 100 | Loudness at the end of this effect. |
| Thresh | 0 to 100 | The level at which it starts to act. |
| DC Thresh | 0 to 100 | The screw inside the original: low is a hard knee, high a long soft one that starts later. |
| Time | 1 to 6 | Six settings for how quickly it reacts and lets go; 5 and 6 let go slowly after long loud passages. |
| SC Cut | 20 to 500 | Keeps low notes from triggering it: against pumping. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |

Starting points: Always on; Thick; Slow glue.

### Twin Boost

*One or two MOSFET boosters. Circuit model. Load about 5 %.*

One or two MOSFET boosters in a row. The first alone is loud, open and clean; with the second it overdrives itself, still very touch-sensitive.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Second | Off, On | Switches the second booster on. |
| Gain 2 | 0 to 100 | How hard it is driven: more distortion and sustain. |

Parts: In nF, Link nF, Load k, Pot k, Vth V, Supply V.

Starting points: Clean boost, 6 dB; Solo boost, 10 dB; Two stages, driven.

### Warm Boost

*Small FET booster. Circuit model. Load about 6 %.*

A small booster: up to 20 dB, clean at first and pleasantly thick when it hits an amp. Bass and Bright choose how much body and top it has.

| Knob | Range | What it does |
|---|---|---|
| Boost | 0 to 100 | How much it lifts the signal. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Bass | Lean, Fuller, Full | The lows. |
| Bright | Off, On | Lifts the very top. |

Parts: In k, Source k, Drain k, Presnc nF, Cut nF, Cut-off V, Supply V.

Starting points: Always on, warm; Bright lift; Solo.

## WAH: wahs and moving filters

### Auto Wah

*Filter that moves by itself. Own design. Load about 2 %.*

A filter that moves without a foot: with your picking, as a wave, in steps in time, or at random. It listens to the clean guitar, so it also works behind a drive.

| Knob | Range | What it does |
|---|---|---|
| Mode | Touch, Wave, Steps, Random | Which way it works. |
| Sens | 0 to 100 | How easily your playing sets it off. |
| Range | -100 to 100 | How far it reaches. |
| Freq | 60 to 4000 | The frequency it works at. |
| Reso | 0.5 to 15 | How sharp the filter's peak is. |
| Type | Low-pass, Band-pass, High-pass, Notch | Which kind. |
| Attack | 1 to 500 | How quickly it reacts to a new note. |
| Release | 10 to 2000 | How quickly it lets go. |
| Rate | 0.1 to 20 | How fast it moves. With Sync on it is a note value. |
| Pattern | 1 to 8 | Which rhythm or shape it plays. |
| Steep | 0 to 1 | A second filter behind the first. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Funk, up; Bass, low-pass; Down; Steps in time; Slow wave.

### Bass Filter

*Envelope filter for bass. Own design. Load about 2 %.*

An envelope filter made for bass: every note opens it. Wet and Dry have a knob each, and Keep adds the lows back, so the bottom stays while the top quacks. Listens to the clean bass, so it works behind a fuzz.

| Knob | Range | What it does |
|---|---|---|
| Sens | 0 to 100 | How easily your playing sets it off. |
| Wet | 0 to 100 | How loud the moved sound is. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Decay | 20 to 2000 | How long it takes to die away. |
| Reso | 0.5 to 12 | How sharp the filter's peak is. |
| Freq | 40 to 2000 | The frequency it works at. |
| Range | -100 to 100 | How far it reaches. |
| Type | Low-pass, Band-pass | Which kind. |
| Attack | 1 to 200 | How quickly it reacts to a new note. |
| Keep | 0 to 100 | Adds the lows below 120 Hz back. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Quack; Deep and slow; Backwards; Funk, with dry; With dirt.

### Film Wah

*Thick, low wah. Circuit model, own design. Load about 4 %.*

A wah an octave below the usual one, thick and low, for soul and film scores. Our own design.

| Knob | Range | What it does |
|---|---|---|
| Position | 0 to 100 | The treadle. Assign it to the expression pedal. |
| Mode | Wah, Volume | Which way it works. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

Parts: Q k, Sweep nF, Induct mH, In k, Mid ohm, Gain ohm, Bass nF, Supply V.

Starting points: Theme from a film; Low and slow; Cocked.

### Quack

*Three envelope filters. After a classic design. Load about 4 %.*

Three envelope filters: a funky, slightly rough one, a vocal one with a slow light coupler, and a ladder filter that can whistle. Pick harder and they open further. First in the chain, before drives.

| Knob | Range | What it does |
|---|---|---|
| Model | Funk, Vocal, Ladder | Which of the models inside. |
| Sens | 0 to 100 | How far your picking opens the filter. |
| Freq | 0 to 100 | Where the filter rests before you play. |
| Reso | 0 to 100 | How sharp and vocal it is, 50 as designed; the ladder whistles near the top. |
| Range | Lo, Mid, Hi | Micro V: its Frequency switch. Ladder: half an octave higher each. No effect on the 440. |
| Attack | 0 to 100 | How fast it opens, 50 as designed. |
| Decay | 0 to 100 | How slowly it closes, 50 as designed. |
| Down | 0 to 1 | Sweeps downwards instead of up. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Funk up; Quack, bright; Vowel; Fat bass sweep; Down, slow.

### Range Wah

*Wah: six ranges, Q, boost. Circuit model, own design. Load about 4 %.*

A wah with six ranges, a knob for sharpness and a boost behind it, our own design. Find your range first, then set Q so that it cuts without screaming.

| Knob | Range | What it does |
|---|---|---|
| Position | 0 to 100 | The treadle. Assign it to the expression pedal. |
| Version | 9 V, 18 V | Which build of the pedal: changes all its parts at once. |
| Range | Lowest, Low, Middle, High, Higher, Highest | Six sweeps, from bass guitar to very high. |
| Q | 0 to 100 | Sharpness of the peak: round to the left, cutting to the right. |
| Boost | 0 to 100 | Lifts the wah by up to 17 dB; 0 is off. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

Parts: Damp k, Induct mH, In k, Mid ohm, Gain ohm, Bass nF.

Starting points: Middle range; Low and round; High, sharp; Lead boost.

### Sweep

*Free filter pedal. Own design. Load about 1 %.*

A wah you design yourself: heel and toe frequency, sharpness, pedal curve and boost. Also a swept low-pass, high-pass or a vowel-like filter.

| Knob | Range | What it does |
|---|---|---|
| Position | 0 to 100 | The treadle. Assign it to the expression pedal. |
| Heel Hz | 100 to 2000 | The frequency with the heel down. |
| Toe Hz | 500 to 6000 | The frequency with the toe down. |
| Q | 0.5 to 15 | How narrow the band is: higher is narrower. |
| Type | Wah, Low-pass, High-pass, Vowel | Which kind. |
| Curve | 0 to 100 | The shape of the way between the two ends. |
| Boost dB | 0 to 20 | A clean lift, in dB. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Smooth | 0 to 100 | Softens steps and edges. |

Starting points: Classic range; Low, for bass; Cocked mid boost; Synth low-pass.

### Vocal Wah

*Three older wah voicings. Circuit model. Load about 4 %.*

Three wahs of the older kind: Bright, the smoother and more vocal one, and one for bass that keeps the lows.

| Knob | Range | What it does |
|---|---|---|
| Position | 0 to 100 | The treadle. Assign it to the expression pedal. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Bright, Vocal, Bass | Which build of the pedal: changes all its parts at once. |

Parts: Q k, Sweep nF, Induct mH, In k, Mid ohm, Gain ohm, Bass nF, hFE, Supply V.

Starting points: Bright; Vocal; Bass.

### Vowel

*Talking filter. Own design. Load about 4 %.*

Makes the guitar speak. Choose two vowels and go between them with the pedal, the picking or a wave. Likes a distortion in front.

| Knob | Range | What it does |
|---|---|---|
| Position | 0 to 100 | The treadle. Assign it to the expression pedal. |
| From | Ee, Ih, Eh, Ae, Ah, Aw, Uh, Oo | What you start from. |
| To | Ee, Ih, Eh, Ae, Ah, Aw, Uh, Oo | Where you want to end up. |
| Sens | -100 to 100 | How easily your playing sets it off. |
| Rate | 0.1 to 10 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Sharp | 0 to 100 | How clearly the vowel is spoken. |
| Size | 60 to 170 | How large the room is. |
| Buzz | 0 to 100 | How much it buzzes. |
| Smooth | 0 to 100 | Softens steps and edges. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Picking says wow; Pedal, ah to ee; Wah wah by itself.

### Wah

*Inductor wah. Circuit model. Load about 4 %.*

The inductor wah everyone knows, modeled part by part. Linked to the expression pedal; the toe switch changes between wah and volume.

| Knob | Range | What it does |
|---|---|---|
| Position | 0 to 100 | The treadle. Assign it to the expression pedal. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

Parts: Q k, Sweep nF, Induct mH, In k, Mid ohm, Gain ohm, Bass nF, Supply V.

Starting points: Cocked, low vowel; Cocked, nasal lead; Toe, thin and bright.

## DST: overdrive, distortion, fuzz

### 18V Boost

*Loud booster on 18 volts. Circuit model. Load about 12 %.*

A louder relative of 70s Drive on 18 volts. Clean it is a gorgeous preamp; turned up, a wide fuzz-like overdrive.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Treble | 0 to 100 | The highs. |
| Bass | 0 to 100 | The lows. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Later, Early | Which build of the pedal: changes all its parts at once. |

Parts: In nF, Gain uF, Feed k, Cut pF, Treble nF, Bass nF, hFE, Source k, Supply V.

Starting points: Loud and clean; Woolly fuzz-drive; Early unit, solo.

### 70s Drive

*Transistor drive, tone knobs. Circuit model. Load about 12 %.*

A 1970s-style transistor overdrive: from sparkling preamp to a fuzzy, open roar, with active Bass and Treble.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Treble | 0 to 100 | The highs. |
| Bass | 0 to 100 | The lows. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Standard, Other units | Which build of the pedal: changes all its parts at once. |

Parts: In nF, Gain uF, Feed k, Cut pF, Treble nF, Bass nF, hFE, Source k, Supply V.

Starting points: Treble lead; Dirty rhythm; Clean boost.

### Amp Drive

*Big, open overdrive. Circuit model. Load about 9 %.*

Big, open and amp-like, between overdrive and distortion. HP gives more bite and lows, LP stays closer to the amp. Six builds.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Version | Type 1, Type 2, Type 3, Type 4, Type 5, Type 6 Ge | Which build of the pedal: changes all its parts at once. |
| HP / LP | HP, LP | High Peak: more bite and lows. Low Peak: closer to the amp. |
| Diode up | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diode dn | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain k, Gain nF, Hi cut nF, Low 2 nF, Tone nF, Supply V.

Starting points: Edge of breakup; Crunch, HP; Loud lead; Type 5, raw; Type 6, softer.

### Arena

*1980s headphone-amp sound. Circuit model. Load about 11 %.*

The sound of 1980s arena rock through headphones: compressed, smooth, endless sustain with a hollow middle, and sparkling cleans. No amp and no cabinet block after it; a chorus and an echo suit it.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Drawing, As found | Which build of the pedal: changes all its parts at once. |
| Mode | Distortion, Edge, Clean 1, Clean 2 | Which way it works. |
| Sens | 0 to 100 | The trimmer inside: how much of the guitar reaches the compressor. |
| Comp | 0 to 100 | How quickly the compressor grabs. 100 is the original; lower lets the pick through. |

Parts: Clip D, In nF, Body nF, Hold nF, Dist k, Dist nF, Low nF, Notch nF, Top nF.

Starting points: Arena lead; Thin rhythm; Chorus-ready clean; Glassy clean.

### Balance Fuzz

*Germanium, long sustain. Circuit model. Load about 13 %.*

A germanium fuzz: thick, long, and shaped by Balance and Timbre together.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Timbre | 0 to 100 | How bright the fuzz is. |
| Balance | 0 to 100 | The balance between the two halves of the sound. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Bias | 0 to 100 | The working point of the circuit: changes feel and character more than level. |

Parts: In nF, Emit uF, Thin nF, Fat nF, hFE 1-2, hFE 3, Leak 3 mA, Source k, Supply V.

Starting points: Long sustain; Dark violin; Sharp.

### Bark Brit

*1980s amp preamp, in FETs. Circuit model. Load about 13 %.*

A 1980s British-style preamp as a pedal: tight, barking rhythm. Takes a boost in front as an amp does.

| Knob | Range | What it does |
|---|---|---|
| Master | 0 to 100 | Loudness at the end of this effect. |
| Bass | 0 to 100 | The lows. |
| Mid | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |

Parts: Fat nF, Bright pF, Peak pF, Link nF, Cold k, Slope k, Cab nF, Cut-off V, Supply V.

Starting points: Crunch rhythm; Full gain; Tight, for a boost in front.

### Bass Combo

*Big bass amp, in FETs. Circuit model. Load about 20 %.*

A very large bass amp as a pedal: keeps the lows and growls when dug into. Mode Desert has far more gain, up to a fuzz. It never gets quite clean by its Gain alone: turn the instrument's volume down for that.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Mode | Classic, Desert | Which way it works. |

Parts: Link nF, Bright pF, Treble pF, Bass nF, Top nF, Source 1 k, Cut-off V, Supply V.

Starting points: Bass, thick; Bass, growl; Guitar, thick; Desert fuzz.

### Bass Direct

*Bass preamp for direct playing. Circuit model. Load about 9 %.*

The bass amp in a box: scooped, with a bright click and a grind that stays tight. For a mixer or a full-range speaker, without amp and cabinet blocks. Blend brings the plain bass back.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Blend | 0 to 100 | How much goes through the amp simulation; the rest is the plain bass. Presence and Drive only work on the simulation. |
| Presence | 0 to 100 | The very top, above Treble. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |

Parts: In nF, Scoop nF, Pres nF, Drive pF, Cab nF, Mid nF, Supply V.

Starting points: Fat and clean; Rock with a click; Grind over clean lows; Reggae, dark.

### Bass Direct2

*Bass preamp with a Mid control. Circuit model, own design. Load about 12 %.*

Darker than Bass Direct, with a Mid control and a choice of frequencies for Mid and Bass. Drive goes from clean to a soft, thick clip.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Blend | 0 to 100 | How much goes through the amp simulation; the rest is the plain bass. Presence and Drive only work on the simulation. |
| Presence | 0 to 100 | The very top, above Treble. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Bass | 0 to 100 | The lows. |
| Mid | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Bass 40Hz | 80 Hz, 40 Hz | Where Bass works: 80 Hz, or lower and deeper at 40 Hz. |
| Mid 1kHz | 500 Hz, 1 kHz | Where Mid works: 500 Hz or 1 kHz. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Scoop nF, Drive pF, Cab nF, Supply V.

Starting points: Modern slap; Growl in the middle; Thick clip; Deep, 40 Hz.

### Bass Fuzz

*Giant fuzz made for bass. Circuit model. Load about 15 %.*

A giant bass fuzz made for bass, wild on guitar. Pinch starves it until it gates and splutters.

| Knob | Range | What it does |
|---|---|---|
| Output | 0 to 100 | Loudness at the end of this effect. |
| EQ | 0 to 100 | From bass to treble. |
| Pinch | 0 to 100 | Starves the fuzz until it gates. |
| Wool | 0 to 100 | How much fuzz. |
| Low | Full, Some, Lean | The lows. |

Parts: In nF, Shunt nF, Emit uF, Treble nF, Bass nF, hFE, Source k, Supply V.

Starting points: Bass guitar, huge; Gated; Guitar, less low end.

### Bass Grind

*Modern bass distortion. Circuit model. Load about 22 %.*

Modern bass distortion: grinding highs over a clean, solid low end that Blend keeps in place. Attack and Grunt set how much treble and bass are driven.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Era | 0 to 100 | The knob of the Vintage version: from flat mids to scooped. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Version | Modern, Vintage | Which build of the pedal: changes all its parts at once. |
| Attack | Boost, Flat, Cut | How much treble is driven: boost, flat or cut. |
| Grunt | Least, Middle, Most | How much bass is driven. |

Parts: In nF, Gain k, CMOS k, Top pF, Scoop nF, Cut nF, Supply V.

Starting points: Modern bass growl; Tight metal bass; Clean low end, light grit; Vintage, warm; Guitar, all drive.

### Bass Octave

*Bass octave fuzz, clean blend. Circuit model. Load about 25 %.*

A bass octave fuzz: a transformer folds the note up an octave, a two-voice filter gives it a brassy honk, and the clean bass stays beside it. Rare and spluttery; good on guitar too.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Bass Vol | 0 to 100 | How much of the clean, unfuzzed sound stays. |
| Brass Vol | 0 to 100 | How much of the octave fuzz comes in. |
| Sens | 0 to 100 | How hard the octave fuzz is driven. Low settings gate and splutter. |
| Harmonic | Low, High | High adds the octave as it leaves the transformer, before the filter: brighter and clearer. |
| Brass | Brass 1, Brass 2 | The filter's voice: 1 honks higher up, 2 lower and thicker. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Fuzz nF, Trafo H, Octave nF, Filter nF, Notch nF, hFE, Supply V.

Starting points: Bass, clean below; Brass section; Dark, Brass 2; Guitar octave.

### Bass Split

*Clean lows, driven highs. Own design. Load about 4 %.*

Parts the bass in two: the lows stay clean and level, only what lies above Split is driven. So the ground never thins out, however hard the top is pushed. Works on low-tuned guitars too.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Voice | Warm, Hard, Fuzz, Upper | Which amp, or which voicing. |
| Split | 80 to 800 | Where the clean lows end and the drive begins. |
| Lows | 0 to 100 | Level of the clean lows. |
| Highs | 0 to 100 | Level of the driven highs. |
| Hold | 0 to 100 | How firmly the lows are held level. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Bite | 0 to 100 | Moves the mids into the drive. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Warm edge; Rock; Fuzz over clean lows; Octave on top; Metal.

### Bias Fuzz

*Every bias on a knob. Circuit model. Load about 15 %.*

Every bias point on a knob: squeals, gated velcro, broken-radio noises, and good fuzz in between. Small turns matter. Mind the volume.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Gate | 0 to 100 | How soon it falls silent between notes. |
| Comp | 0 to 100 | How hard the first stage is squeezed. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Stab | 0 to 100 | Unstable by design: pitch and squeal of the oscillation. |
| Soft | 0 to 100 | Softens the edges. |
| Body | 0 to 100 | How full the low mids are. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |

Parts: In uF, Couple nF, Leak mA, hFE 2, hFE 3, Source k, Supply V.

Starting points: Velcro gate; Smooth and full; Classic start; Lower voltage, squeals by itself.

### Big Brit

*Large 1970s amp, in FETs. Circuit model. Load about 17 %.*

A big 1970s British-style amp built of transistors, two on top of each other like valves: open crunch that gets loud and wide. Voice changes the lows and the treble in front of Gain.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Voice | Vintage, Tight | Which amp, or which voicing. |
| Bright | Off, Bright, Brighter | Lifts the very top. |

Parts: Link nF, Pad pF, Tone nF, Top nF, Source k, Cut-off V, Supply V.

Starting points: Crunch rhythm; Wide open; Bright and tight.

### Blend Drive

*Drive with clean guitar in it. Circuit model. Load about 17 %.*

Mixes clean guitar in with the drive. At low Gain with Output up it is a push that keeps your sound and adds body, best into an amp that already breaks up.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Treble | 0 to 100 | The highs. |
| Output | 0 to 100 | Loudness at the end of this effect. |
| Version | Standard, Schottky, Tone mod, Bass mod | Which build of the pedal: changes all its parts at once. |
| Diode + | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diode - | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon | What does the clipping. Each kind changes how soon and how hard it clips. |
| Op-amp | As built, TL072, JRC4558, NE5532, MC1458 | The chip inside. It changes the speed and the top end when driven hard. |

Parts: Clean, Clip ohm, Gain ohm, Smooth pF, Top pF, Treble nF, Input nF, Supply V.

Starting points: Clean lift; Touch of hair; Full drive; Bass mod, neck pickup.

### Blend Fuzz

*Octave fuzz with a clean blend. Circuit model. Load about 22 %.*

Octave fuzz with Blend for a little clean guitar, a deep scoop, and Boost that fills it in. Huge, doomy chords.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Boost | 0 to 1 | How much it lifts the signal. |

Parts: Octave D, Clip D, In nF, Fuzz nF, Bias k, High nF, Low nF, hFE, Supply V.

Starting points: All in; Half clean; Boost, for solos.

### Bloom Drive

*Overdrive with more bass. Circuit model. Load about 7 %.*

An overdrive with soft clipping, more bass than most, little compression and sparkle. Bright drives harder.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Glass | 0 to 100 | From dark to glassy. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Version | Standard, Bright | Which build of the pedal: changes all its parts at once. |
| Diode up | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diode dn | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain k, Gain nF, Cut pF, Smooth nF, Glass nF, Drive k, Supply V.

Starting points: Low gain, full; Singing lead; Brighter.

### Body Drive

*Dark, full overdrive. Circuit model. Load about 7 %.*

Dark, full overdrive with one clever Body control that acts before and after the clipping. Warm rhythm sounds.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Body | 0 to 100 | How full the low mids are. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain k, Gain nF, Fat uF, Cut pF, Smooth nF, Bright nF, Supply V.

Starting points: Full and dark; Middle; Clear cut.

### Boost Sustn

*Booster into sustaining fuzz. Circuit model. Load about 26 %.*

A germanium treble booster in front of a sustaining fuzz: from almost clean with little Distortion to a wall of sustain with a sharp attack.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Distortion | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Boost | 0 to 100 | How much it lifts the signal. |
| Bias | Standard, Colder | Standard as on the drawing. Colder: the booster starts to clip earlier. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Boost nF, Clip nF, Smooth pF, Emit ohm, Low nF, High nF, Source k, Supply V.

Starting points: Wall of sustain; Sharp attack; Nearly clean.

### Brit Box

*Crunch pedal with a tone stack. Circuit model. Load about 8 %.*

An amp-like crunch pedal with a full tone stack: rhythm and lead.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Bass | 0 to 100 | The lows. |
| Mid | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain nF, Link nF, Cut pF, Clip ohm, Treble nF, Bass nF, Supply V.

Starting points: British crunch; Lead; Scooped.

### Brit Fuzz

*1960s three-transistor fuzz. Circuit model. Load about 24 %.*

A family of British-style germanium fuzzes: a raspy early kind, and the fat, sustaining later kind with a tone control.

| Knob | Range | What it does |
|---|---|---|
| Fuzz | 0 to 100 | How much fuzz. Many fuzzes sound best near the top, with the guitar's volume as the real control. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Version | Early 1, Early 2, Later 1, Later 2, Later 3 | Which build of the pedal: changes all its parts at once. |
| Guitar | 0 to 100 | The guitar's own volume knob, as the circuit feels it. |
| Pickup | Buffer, Single coil, Humbucker | Rebuilds a guitar's pickup in front, for circuits that react to it. Buffer is no pickup. |

Parts: Bias 1 k, Bias 3 k, hFE 1-2, hFE 3, Leak 1-2, Leak 3, In nF, Couple nF, Supply V.

Starting points: Early snarl; Later, dark; Later, cutting.

### Chewy Fuzz

*Fuzz with four settings. Circuit model. Load about 11 %.*

Lovely, chewy fuzz with four settings from starved to deeply scooped. Off to its own corner of vintage strangeness.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Fuzz | 0 to 100 | How much fuzz. Many fuzzes sound best near the top, with the guitar's volume as the real control. |
| Mode | Starved, Full bias, Deep scoop, No tone knob | Which way it works. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Clip nF, High nF, Low nF, Starve k, Smooth pF, hFE, Supply V.

Starting points: Fat fuzz; Scooped; Tone out, loud mids; Dying battery.

### Chime

*Bright combo amp, in FETs. Circuit model. Load about 18 %.*

A bright, chiming combo amp as a pedal: lean lows in front of a lot of gain, so it chimes when Gain is low and sings when it is up. It never gets quite clean by its Gain alone: turn the instrument's volume down for that.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |

Parts: In nF, Link pF, Treble pF, Bass nF, Top nF, Cut-off V, Supply V.

Starting points: Chime; Bright crunch; Singing, darker.

### Clear Blues

*Transparent overdrive. Circuit model. Load about 9 %.*

A transparent overdrive for dynamic players: bass is cut before the drive and treble after it, so the core stays. Edge and Mid are its tone switches.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Edge | Stock, Glass, Edge | How hard the edges are. |
| Mid | None, A, B, A and B | The mids. |
| Diodes 1 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diodes 2 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Edge k, Body k, Cut pF, Treble nF, Bass uF, Supply V.

Starting points: Nearly clean; Blues rhythm; Lead, full; Bass cut, for a dark amp.

### Clear Boost

*Booster with Bass and Treble. Circuit model. Load about 7 %.*

Two active boosters with real Bass and Treble. Clean stays round; Thick drives more. Bass keeps the bottom for bass guitar.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Treble | 0 to 100 | The highs. |
| Bass | 0 to 100 | The lows. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Version | Thick, Clean, Bass | Which build of the pedal: changes all its parts at once. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, In k, Cut pF, Treble nF, Bass nF, Smooth nF, Supply V.

Starting points: Always on, clear; Warm rhythm; Solo push; Bass guitar, warm.

### Clear Drive

*Transparent overdrive. Circuit model. Load about 8 %.*

The transparent overdrive: Bass works before the clipping, Treble after it, both as cuts, so your guitar and amp stay what they are. Sweeter is the softer version.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Version | Standard, Sweeter | Which build of the pedal: changes all its parts at once. |
| Clip | Two and two, One and one, One and two | Which clippers work, on both halves of the wave. |

Parts: In nF, Gain k, Mid nF, Cut pF, Treble nF, Smooth nF, Supply V.

Starting points: Transparent, always on; Rhythm; Sweeter; Squeezed lead.

### Console

*Console channel with EQ. Circuit model. Load about 21 %.*

The console channel on countless records: a full, solid amplifier with broad, musical bands. Turn Gain up on Mic and it clips like a guitar plugged straight into the desk. Works before a drive or after the cabinet.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Mic | Line, Mic | Mic adds 20 dB: with Gain up the channel distorts. |
| High | 0 to 100 | The highs. |
| Mid | 0 to 100 | The mids. |
| Mid Freq | 360 Hz, 700 Hz, 1.6 kHz, 3.2 kHz, 4.8 kHz, 7.2 kHz | Where the middle control works. |
| Low | 0 to 100 | The lows. |
| Low Freq | 35 Hz, 60 Hz, 110 Hz, 220 Hz | Where Contour ends. |
| HP Freq | Off, 50 Hz, 80 Hz, 160 Hz, 300 Hz | Cuts everything below this frequency. |
| Fader | 0 to 100 | The level into the output stage: high also clips that one. |

Parts: High nF.

Starting points: Warm and solid; Straight into the desk; Vocal-like lead; Bass guitar.

### Contour

*High gain with a mid scoop. Circuit model. Load about 11 %.*

Tight bass, a lot of gain, and a Contour that scoops the mids. A 1990s alternative sound.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Bass | 0 to 100 | The lows. |
| Contour | 0 to 100 | Scoops the mids. |
| Treble | 0 to 100 | The highs. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain nF, Link nF, Cut pF, Treble nF, Bass nF, Fizz pF, Supply V.

Starting points: British metal; Scooped; Mid lead.

### Cream Drive

*Two soft clippers in a row. Circuit model. Load about 12 %.*

Two soft clippers in a row for a creamy, singing lead that never gets harsh, with three tone controls. Bigger is leaner in the bass and has more level.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Bass | 0 to 100 | The lows. |
| Mid | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Standard, Bigger | Which build of the pedal: changes all its parts at once. |
| Diodes 1 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diodes 2 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Soft 1 k, Soft 2 k, Cut 1 pF, Cut 2 pF, Supply V.

Starting points: Creamy lead; Light crunch; Mid push; Bigger.

### Depth Fuzz

*Gated two-transistor fuzz. Circuit model. Load about 10 %.*

Two gated transistors and a Depth knob between a thick and a wasp-thin sound.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Depth | 0 to 100 | From a thick to a thin sound. |
| Version | Standard, Second, Third | Which build of the pedal: changes all its parts at once. |
| Mode | Original, More bass | Which way it works. |

Parts: In nF, Link nF, Fuzz nF, Clean nF, Load 1 k, Load 2 k, Shunt k, hFE, Source k, Supply V.

Starting points: Garage; All buzz; Third, bass added.

### Desk Fuzz

*Transistors and transformer. Circuit model. Load about 8 %.*

One silicon and one germanium transistor into a transformer, like the input of an old mixing desk. Fat boost at first, spluttering fuzz at the end.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Low Cut | 0 to 100 | Takes lows out of the effect. |
| Gain Mode | Low, Middle, High | Three ranges of gain. |
| Trim | 0 to 100 | The trimmer inside the pedal. |

Parts: Drive nF, Smooth nF, Trafo H, Ge hFE, Leak uA, Source k, Supply V.

Starting points: Low gain, always on; Desk crunch; Fuzz edge; Thin and sharp.

### Direct

*Amp, speaker, microphone. Circuit model. Load about 13 %.*

Amp, speaker and microphone in one small box, for playing straight into a mixer or headphones. Leave the amp and cabinet blocks off, or set Speaker to off and play into a real amp.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Low | 0 to 100 | The lows. |
| High | 0 to 100 | The highs. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Amp | Tweed, British, California | Which amp it follows, or how much amp there is behind it. |
| Mod | Clean, High gain, Hot wired | A slow movement of the sound. |
| Mic | Classic, Center, Off axis | Which microphone, and where. |
| Speaker | Off, On | Off for use into a real amp. |

Parts: Speaker nF, Scoop nF, Drive pF, Push k, In nF.

Starting points: Tweed, clean; British crunch; British high gain; Californian lead; Into a real amp.

### Doom Fuzz

*Two octave fuzzes, a booster. Circuit model. Load about 19 %.*

Two octave-fuzz voices plus a clean booster, with strong Bass and Treble. For doom and stoner rock.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Mode | Fuzz I, Fuzz II, Gain boost | Which way it works. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Dark nF, Scoop nF, Fuzz2 nF, Bass nF, Treble nF, Supply V.

Starting points: Fuzz I, doom; Fuzz II, thick; Boost; Fuzz I, low gain.

### Doom Sustain

*Sustaining fuzz with more bass. Circuit model. Load about 18 %.*

A sustaining fuzz for doom: far more bass into the fuzz. High opens the top on the bass side of Tone, Lo input leaves more headroom, germanium squashes more.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Fuzz | 0 to 100 | How much fuzz. Many fuzzes sound best near the top, with the guitar's volume as the real control. |
| High | 0 to 100 | Gives the highs back when Tone is turned towards bass. |
| Input | Hi, Lo | Lo sends less into the fuzz: cleaner, for hot pickups or a pedal in front. |
| Clip 2 | Silicon, Germanium | What clips second: silicon for the classic sound, germanium for a softer, more squashed one. |
| Diodes 1 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Link nF, Clip nF, Smooth pF, Emit ohm, Low nF, High nF, Supply V.

Starting points: Doom; Open and clear; Germanium squash; Bass guitar.

### Double Grind

*Two bass distortions in one. Circuit model. Load about 16 %.*

Two bass distortions side by side: one tight and biting, one raw and thick. Mod goes from one to the other, Blend brings back the clean bass, and Bass, Mid and Treble shape both.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Mod | 0 to 100 | From the tight, biting distortion on the left to the raw, thick one on the right. |
| Blend | 0 to 100 | How much is distorted; the rest is the clean bass. |
| Bass | 0 to 100 | The lows. |
| Mid | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Low | Off, On | More lows into the distortion. |
| Hi-mid | Off, On | More bite, for both distortions. |

Parts: Low nF, Bite nF, Alpha nF, Omega nF, Supply V.

Starting points: Tight and biting; Raw and thick; Clean with an edge; Wall of bass.

### Feed Dist

*Feedback on command. Circuit model. Load about 12 %.*

A fat distortion that feeds back on command: hold a note, switch Press on, and a tone at its pitch or an octave above swells up and stays until you let go. Put Press on a footswitch.

| Knob | Range | What it does |
|---|---|---|
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Dist | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Overtone | 0 to 100 | Pitch of the feedback: your note to the left, the octave above to the right. |
| Press | Off, On, By itself | The pedal held down: catches the note and feeds back. By itself does it half a second into a note. |
| Swell | 0 to 100 | How fast the feedback grows, 50 as designed. |
| Vibrato | 0 to 100 | How much the feedback shakes, 50 as designed. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain k, Clip nF, Bass nF, Treble nF, Supply V.

Starting points: Distortion; Feeds back, note; Feeds back, octave; Slow swell.

### Filter Dist

*Op-amp distortion with filter. Circuit model. Load about 16 %.*

From gritty overdrive to a thick wall that is nearly a fuzz. Filter works backwards: turning it up makes it darker. Versions differ in clipping diodes and op-amp.

| Knob | Range | What it does |
|---|---|---|
| Distortion | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Filter | 0 to 100 | Which kind of filter, or how far it closes. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Early FET, Early 80s, Mid 80s, Later, LED clip, Germanium, Later OP07 | Which build of the pedal: changes all its parts at once. |
| Diode + | As built, Silicon, Germanium, Red LED, Schottky, None | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diode - | As built, Silicon, Germanium, Red LED, Schottky, None | What does the clipping. Each kind changes how soon and how hard it clips. |
| Op-amp | As built, LM308, OP07, 741, TL071 | The chip inside. It changes the speed and the top end when driven hard. |

Parts: Comp pF, R5 ohm, C6 uF, R4 ohm, FB pF, R6 ohm, C8 nF, Supply V.

Starting points: Rhythm crunch; Later lead; LED clip, open; Fuzzy, all the way.

### First Fuzz

*Early-1960s fuzz. Circuit model. Load about 11 %.*

In the manner of the earliest fuzz boxes: thin, brassy, dying away in splutters.

| Knob | Range | What it does |
|---|---|---|
| Attack | 0 to 100 | How much fuzz. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

Parts: In k, Bias 2 k, Bias 3 k, Out nF, hFE, Leak 1 uA, Leak 2 uA, Leak 3 uA, Battery V.

Starting points: Brassy riff; Dying battery; Full attack.

### Flat Sustain

*Sustain without mid scoop. Circuit model. Load about 17 %.*

Sustaining fuzz with a plain treble cut in place of the scoop, so the mids stay and leads cut through. The Raw builds have much less gain.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Version | Long, Raw 1, Raw 2 | Which build of the pedal: changes all its parts at once. |
| Diodes 1 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diodes 2 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Link nF, Clip nF, Smooth pF, Emit ohm, Tone nF, Fat ohm, Supply V.

Starting points: Long lead; Long, rhythm; Raw; Raw 2, thick.

### Focus Fuzz

*Sustain with Focus and Mids. Circuit model. Load about 21 %.*

A sustaining fuzz you can shape: Pre drives it, Focus tightens the bass before the fuzz, Mids fills the scoop.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Pre | 0 to 100 | How much the booster in front drives the fuzz. |
| Focus | 0 to 100 | Up: less bass goes into the fuzz, for a tighter sound. |
| Mids | 0 to 100 | Fills the hole in the middle of the tone control. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Clip nF, Smooth pF, Emit ohm, Low nF, High nF, Supply V.

Starting points: Tight riffs; Mids forward lead; Classic scoop.

### Follow Dist

*Follows your picking. Circuit model. Load about 13 %.*

A distortion whose gain follows your picking: soft is clean-ish, hard gets dense. Unleashed gives it more.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| React | 0 to 200 | How much the gain follows your picking. |
| Mode | Normal, Unleashed | Which way it works. |
| Bass | Normal, More | The lows. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Opto ohm, Decay nF, Couple nF, Cut pF, Tone nF, Supply V.

Starting points: Clean until you dig in; Gritty rhythm; Unleashed, held back; Unleashed, wild; Bass guitar.

### Full Drive

*Full lows, no mid hump. Circuit model. Load about 15 %.*

A session overdrive: full low end, no mid hump, natural. Spectrum moves bass and treble together. Two versions.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Spectrum | 0 to 100 | Bass and treble together: right is brighter and fuller. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Bass Cut | 0 to 100 | Takes lows out before the drive: tighter. |
| Version | Standard, Newer | Which build of the pedal: changes all its parts at once. |
| Soft D + | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Soft D - | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Hard D | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Boost dB, Cut pF, In nF, Peak nF, Gain k, Supply V.

Starting points: Session rhythm; Full lead; Tightened low end; Boosted.

### Full Drive 2

*Full range, with Mid control. Circuit model. Load about 24 %.*

A relative of Full Drive with Low Cut, a real Mid control and ODC for more punch.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Spectrum | 0 to 100 | Bass and treble together: right is brighter and fuller. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Low Cut | 0 to 100 | Takes lows out of the effect. |
| Mid | 0 to 100 | The mids. |
| ODC | 0 to 100 | Clipping with more punch. |
| Soft D + | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Soft D - | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Hard D | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Boost dB, Cut pF, In nF, Peak nF, Supply V.

Starting points: Low gain, open; Punchy, ODC up; Mid push for solos.

### Glam Fuzz

*1970s style, one stage fewer. Circuit model. Load about 15 %.*

A 1970s sustaining fuzz with one clipping stage fewer: rawer, more open and less smooth. The Bass build is the dark one.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Fuzz | 0 to 100 | How much fuzz. Many fuzzes sound best near the top, with the guitar's volume as the real control. |
| Version | 1976, Second, Third, Bass | Which build of the pedal: changes all its parts at once. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Link nF, Clip nF, Smooth pF, Load k, Emit ohm, Low nF, High nF, hFE, Supply V.

Starting points: Glam rhythm; Second, lead; Third, brighter; Bass.

### Glass Pre

*Clean, much headroom. Circuit model. Load about 12 %.*

Not a drive but a preamp with lots of headroom: glassy, fast and big, breaking up only when pushed hard.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |

Parts: In nF, Source 1 k, Source 2 k, Bright nF, Treble nF, Bass nF, Boot nF, Supply V.

Starting points: Clean sparkle; Touch sensitive; Pushed.

### Glassy Drive

*Drive with single transistors. Circuit model. Load about 18 %.*

Discrete transistors instead of op-amps give it a glassy, biting drive that follows every pick stroke. Bright: pairs well with a darker amp.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Version | Standard, Modified | Which build of the pedal: changes all its parts at once. |
| Bass | 0 to 100 | The lows. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Low nF, Gain 1 ohm, Gain 2 ohm, Mid nF, Cut pF, Tone nF, Treble nF, Supply V.

Starting points: Clean push; Glassy crunch; Raw lead; Modified.

### Halo Fuzz

*Octave fuzz with a clean blend. Circuit model. Load about 17 %.*

A nasty octave fuzz with a Balance that keeps your clean guitar underneath.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Balance | 0 to 100 | The balance between the two halves of the sound. |
| Texture | 0 to 100 | How torn the fuzz is. |
| Octave | 0 to 100 | The octave: on, or how strong. |
| Boost | Off, On | How much it lifts the signal. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Drive uF, hFE, Source k, Supply V.

Starting points: Clean with a halo; Octave in front; Bass guitar blend.

### Hard Dist

*Bright, hard distortion. Circuit model. Load about 9 %.*

Bright, hard distortion with scooped mids. Loves an amp that is already a little dirty. Two versions, early and later.

| Knob | Range | What it does |
|---|---|---|
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Dist | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Version | Pre-1994, Post-1994 | Which build of the pedal: changes all its parts at once. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Low nF, Gain k, Cut pF, Boost ohm, Clip nF, Bass nF, Treble nF, Supply V.

Starting points: Grunge; Boost for a crunchy amp; Bright lead.

### Heavy Dist

*Strong low and high mids. Circuit model. Load about 19 %.*

All knobs at full it is the "chainsaw" of early death metal; at less it is a solid 1980s hard-rock distortion.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Low | 0 to 100 | The lows. |
| High | 0 to 100 | The highs. |
| Dist | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Diode up | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diode dn | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Tight nF, Mid nF, High nF, Supply V.

Starting points: Swedish chainsaw; Milder; Low mids first.

### Heavy Sustn

*Sustain, Bass and Treble. Circuit model. Load about 18 %.*

A sustaining fuzz with separate Bass and Treble instead of one Tone knob, and a hotter first stage: very heavy, but it can keep its mids.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Fat nF, Bright nF, Link nF, Clip nF, Smooth pF, Emit ohm, Bass nF, Treb nF, Supply V.

Starting points: Heavy, all lows; Singing lead; Low gain.

### Hot Brit

*Dense lead distortion. Circuit model. Load about 8 %.*

Dense, saturated lead sound with one Tone and a Presence.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Presence | 0 to 100 | The very top, above Treble. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain k, Gain nF, Link nF, Cut pF, Tone nF, Supply V.

Starting points: Eighties rhythm; Lead; Low gain bark.

### Light Drive

*Clear low-gain overdrive. Circuit model. Load about 7 %.*

Clear, airy low-gain drive with hardly any mid hump. For players who want their rig to bloom a little.

| Knob | Range | What it does |
|---|---|---|
| Loudness | 0 to 100 | Loudness at the end of this effect. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Freq | 0 to 100 | The frequency it works at. |
| Diode up | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diode dn | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain k, Mid nF, Bass nF, Cut pF, Smooth nF, Tone nF, Supply V.

Starting points: Always on; Rhythm; All of it.

### Logic Drive

*Overdrive from logic chips. Circuit model. Load about 12 %.*

Two logic-chip inverters used as amplifiers. Open and sparkly when low, a woolly tweed amp on ten when high.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Version | Drive, Fuzz | Which build of the pedal: changes all its parts at once. |
| Boost | Original, More, Most | How much it lifts the signal. |

Parts: In k, In nF, Couple nF, Cut 1 pF, Cut 2 pF, Feed 2 k, Sag k, Supply V.

Starting points: Tweed crunch; Wide open; High gain mod; Fuzz.

### Mid Drive

*Overdrive with a mid hump. Circuit model. Load about 14 %.*

Cuts the lows, pushes the mids, clips softly: tightens a high-gain amp or lifts a solo. Seven versions, from the classic symmetric kind to lopsided clipping and wider voicings.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Version | Classic 1, Classic 2, Lopsided 1, Lopsided 2, More bass, Fatter, Boutique | Which build of the pedal: changes all its parts at once. |
| Diode + | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diode - | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon | What does the clipping. Each kind changes how soon and how hard it clips. |
| Op-amp | As built, JRC4558, MC1458, TL072, NE5532 | The chip inside. It changes the speed and the top end when driven hard. |

Parts: Gain ohm, Bass nF, Min k, Pot k, Smooth pF, Lowpass nF, Tone nF, Supply V.

Starting points: Boost for a driven amp; Blues lead; Classic crunch; Lopsided push; More bass.

### Mid Preamp

*Medium-gain preamp. Circuit model. Load about 10 %.*

A medium-gain preamp with strong Bass and Treble and an extra stage. Smooth sustain; Fuller has more body, Bass is for bass guitar.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Treble | 0 to 100 | The highs. |
| Bass | 0 to 100 | The lows. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Boost | 0 to 100 | How much it lifts the signal. |
| Version | Standard, Fuller, Bass | Which build of the pedal: changes all its parts at once. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Gain k, Gain nF, Cut pF, Tone nF, Treble nF, Bass nF, Supply V.

Starting points: Edge of breakup; Smooth lead; Fuller, thick rhythm; Bass guitar, growl.

### Mid Sweep

*High gain, sweepable mids. Circuit model. Load about 15 %.*

Massive gain with a sweepable, very strong mid control. Use its EQ in small steps.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Low | 0 to 100 | The lows. |
| High | 0 to 100 | The highs. |
| Middle | 0 to 100 | The mids. |
| Mid Freq | 0 to 100 | Where the middle control works. |
| Dist | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Hump k, Hump nF, Tight nF, Scoop k, Low nF, High nF, Supply V.

Starting points: Thrash rhythm; Mids kept, tight; Lead, singing; Low gain crunch.

### Modern Brit

*Modern high-gain preamp pedal. Circuit model. Load about 14 %.*

A modern high-gain amp sound in a box with Bass, Mid, Treble, Presence and Tight. Works alone into a clean amp.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tight | 0 to 100 | Cuts lows before the distortion. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Bass | 0 to 100 | The lows. |
| Mid | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Presence | 0 to 100 | The very top, above Treble. |
| Trim | 0 to 100 | The trimmer inside the pedal. |
| Diodes 1 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diodes 2 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diodes 3 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Smooth nF, Low nF, Supply V.

Starting points: Classic rock; Tight modern; Fat lead.

### Modern Lead

*Smooth, modern high gain. Circuit model. Load about 10 %.*

Smooth, modern high gain that stays clear on chords. Voice picks one of three sets of clippers.

| Knob | Range | What it does |
|---|---|---|
| Dist | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Presence | 0 to 100 | The very top, above Treble. |
| Voice | Germanium, Si and LED, LED | Which amp, or which voicing. |

Parts: In nF, Gain k, Gain nF, Link nF, Cut pF, Tone nF, Supply V.

Starting points: Tight rhythm; Smooth lead; Open, LEDs.

### MOS Drive

*1980s style MOS overdrive. Circuit model. Load about 6 %.*

Warm, natural overdrive with a MOS op-amp and a full three-band tone control.

| Knob | Range | What it does |
|---|---|---|
| Distortion | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Treble | 0 to 100 | The highs. |
| Middle | 0 to 100 | The mids. |
| Bass | 0 to 100 | The lows. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Gain k, Gain nF, Cut pF, Treble pF, Mid nF, Slope k, Supply V.

Starting points: Smooth crunch; Fusion lead; Hard rock.

### Octave Up

*Octave fuzz, no transformer. Circuit model. Load about 20 %.*

The octave fuzz without the transformer, tighter, with a tone control in front of it and the octave on a switch.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Octave | Off, On | The octave: on, or how strong. |
| Oct Trim | 0 to 100 | Trims the two halves of the octave against each other. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Treble pF, Tone nF, Bass nF, hFE, Source k, Supply V.

Starting points: Octave lead; Ring-like, tone down; Fuzz without octave.

### One Trans.

*One-transistor distortion. Circuit model, own design. Load about 6 %.*

One transistor and a few diodes. Round is warm and even; Open is brighter and opens like a cranked British amp; Heavy is thicker and louder. Load, Emitter and the two Diode knobs are the parts builders change.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | More gain: a resistor in front in Round, the emitter in Open and Heavy. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Round, Open, Heavy | Which build of the pedal: changes all its parts at once. |
| Diode up | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diode down | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Load k, Emitter R, Bias k, Out nF, Dark nF, Source k, hFE, Supply V.

Starting points: Round and warm; Cranked amp; Open and loud; Thick; Clean push.

### Parked Fuzz

*Fuzz with a parked filter. Circuit model. Load about 6 %.*

A parked, rough filter fuzz of the mid-1970s kind. Envelope moves the filter by hand; nothing follows your playing.

| Knob | Range | What it does |
|---|---|---|
| Output | 0 to 100 | Loudness at the end of this effect. |
| Envelope | 0 to 100 | Where the filter sits. By hand only; up is higher. |
| Distortion | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Filter nF, Peak k, Gain k, Drive k, Supply V.

Starting points: Shoegaze haze; Dark drone; Barely dirty.

### Percussive

*Dynamic harmonic fuzz. Circuit model. Load about 12 %.*

Strange and dynamic: more harmonics than fuzz, loud, and very sensitive to touch. Biting has more edge.

| Knob | Range | What it does |
|---|---|---|
| Balance | 0 to 100 | The balance between the two halves of the sound. |
| Harmonics | 0 to 100 | How much of the overtones comes through. |
| Version | Stock, Biting | Which build of the pedal: changes all its parts at once. |

Parts: In nF, Bias 1 k, Tail k, Bias 2 k, Load k, Clip k, Cut nF, hFE Ge, hFE Si, Supply V.

Starting points: Even harmonics, light; Biting; Full.

### PLL Harmony

*A voice that locks to yours. After a classic design. Load about 3 %.*

A fuzz that sings in harmony with you: your note as a raw square wave, a second voice that hunts for a multiple of it, and a third a fraction of that. It swoops onto each note and holds it. Track set to 1 follows the wave as the original does: it jumps and warbles whenever it is unsure, and wants single notes, neck pickup, tone rolled back.

| Knob | Range | What it does |
|---|---|---|
| Square | 0 to 100 | Volume of your own note as a square wave. |
| Mult | 0 to 100 | Volume of the voice above. |
| Div | 0 to 100 | Volume of the third voice, a fraction of the one above. |
| Multiple | 1 to 9 | How many times your note's pitch the voice above plays: 2 an octave, 3 an octave and a fifth, 4 two octaves. |
| Divide | 2 to 9 | The third voice is the one above divided by this: 3 over 2 is a fifth above, 1 over 2 an octave below. |
| Preamp | 0 to 100 | How much the note is amplified first: more holds on longer, less stops sooner. |
| Trigger | 0 to 100 | With Track 0: how loud a note must be to count, more asks for louder ones. With Track 1: the original's threshold; away from the middle it is quiet between notes and the square wave becomes narrow. |
| Reach | 0 to 100 | The highest pitch the voice can climb to. High for high multiples, low for calmer tracking. |
| Wobble | 0 to 100 | How directly it is corrected: to the right it overshoots and warbles. |
| Slew | 0 to 100 | How fast it glides to a new note. |
| Speed | Fast, Slow, Slowest | Three capacitors: from a quick chase to swoops of several seconds. |
| Shape | 0 to 100 | Darker to the left, the raw square wave to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: A fifth above; Organ of three; Octave below; Slow swoops; Warble.

### Plug Fuzz

*Tiny raw fuzz. Circuit model. Load about 8 %.*

A tiny fuzz of the kind that plugged straight into the guitar: raw, bright and cutting.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Attack | 0 to 100 | How much fuzz. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In k, In nF, Link nF, Out nF, Tame pF, Gain ohm, hFE, Supply V.

Starting points: Buzz; Full spit; Low.

### Raw Dist

*One op-amp and two diodes. Circuit model. Load about 6 %.*

One op-amp and two diodes: raw, simple hard rock. Bright is cleaner and good as a boost into a loud amp.

| Knob | Range | What it does |
|---|---|---|
| Output | 0 to 100 | Loudness at the end of this effect. |
| Dist | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Version | Raw, Bright | Which build of the pedal: changes all its parts at once. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain k, Gain nF, Cut pF, Clip k, Smooth nF, Treble nF, Source k, Supply V.

Starting points: Early-80s metal; Raw, just breaking; Bright, as a booster; Bright, full.

### Round Drive

*Two-stage overdrive. Circuit model. Load about 21 %.*

A rounder, fuller overdrive with two stages and a tight low end. An easy all-round sound, also for bass.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Diodes 1 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diodes 2 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain ohm, Low nF, Mid nF, Second nF, Smooth nF, Bright nF, Supply V.

Starting points: Warm rhythm; Thick lead; Bright push.

### Round Fuzz

*1960s two-transistor fuzz. Circuit model. Load about 16 %.*

The round two-transistor fuzz of the 1960s, germanium or silicon. Roll the guitar's volume back and it cleans up beautifully. Put it first; Pickup rebuilds the guitar's coil when a buffer comes before it.

| Knob | Range | What it does |
|---|---|---|
| Fuzz | 0 to 100 | How much fuzz. Many fuzzes sound best near the top, with the guitar's volume as the real control. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Germanium, Silicon, Trimmed Ge, Hybrid, Two-stage, Three-stage | Which build of the pedal: changes all its parts at once. |
| Guitar | 0 to 100 | The guitar's own volume knob, as the circuit feels it. |
| Pickup | Buffer, Single coil, Humbucker | Rebuilds a guitar's pickup in front, for circuits that react to it. Buffer is no pickup. |

Parts: Bias 1 k, Bias 2 k, Out Ohm, hFE 1, hFE 2, Leak uA, In nF, Fuzz uF, C-B pF, Supply V.

Starting points: Classic, all up; The same, guitar turned down; Silicon bite; Three-stage sustain.

### Simple Fuzz

*One transistor, one diode. Circuit model, own design. Load about 7 %.*

The simplest kind of fuzz: one transistor, one diode. Thick, square and gated, blooming as the note dies; very big on bass. Bias k tames it.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Darlington, Single | Which build of the pedal: changes all its parts at once. |
| Diode | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Load k, Emitter R, Bias k, Out nF, Dark nF, Source k, hFE, Supply V.

Starting points: Thick and square; Synth-like, gated; Single transistor; Bass guitar, big.

### Singing Fuzz

*Mid-1970s smooth fuzz. Circuit model. Load about 11 %.*

Smooth, singing fuzz: long sustain and rounded highs. Try it before a phaser; Drive below half gives an overdrive.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Link nF, Smooth pF, Loop k, Bass nF, Treble nF, Clip k, Pickup k, hFE, Supply V.

Starting points: Singing fuzz; Into a phaser; Overdrive; Dark and long.

### Six Bass

*Bass preamp and fuzz, 1960s. Circuit model. Load about 16 %.*

The preamp of a big transistor bass amp of the late 1960s: a warm, slightly hollow middle, a tone control with a coil at six frequencies, and a fuzz in front with a germanium transistor. With Fuzz off it is a clean bass preamp.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |
| Effect | 0 to 100 | Boost to the right, cut to the left, at the frequency chosen with Freq. |
| Version | Bass, Guitar | Which build of the pedal: changes all its parts at once. |
| Freq | 65 Hz, 100 Hz, 136 Hz, 250 Hz, 400 Hz, 800 Hz | Where Effect works. |
| Fuzz | Off, On | Switches the fuzz in front on. |
| Attack | 0 to 100 | The fuzz, from thick to bright and biting. |
| Fuzz Vol | 0 to 100 | How loud the fuzz enters the preamp: it can drive it too. |
| Mode | Original, More lows | Original has thin lows in the fuzz; More lows keeps them. |
| Bright | Off, On | Lifts the very top. |

Parts: Coil H, hFE Ge, Couple nF, Scoop nF.

Starting points: Clean, round; Singing middle, 800 Hz; Firm, 250 Hz; Bass fuzz; Guitar fuzz.

### Small Brit

*Small early amp, in FETs. Circuit model, own design. Load about 13 %.*

A small early British amp as a pedal: early, sweet breakup that shifts with the pick.

| Knob | Range | What it does |
|---|---|---|
| Master | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

Parts: Bass uF, Bright pF, Link nF, Tone nF, Cab nF, Drain 1 k, Drain 3 k, Cut-off V, Supply V.

Starting points: Edge of breakup; Volume up; Dark, for neck pickup.

### Soft Clip

*Soft, long-tailed clipping. Circuit model. Load about 8 %.*

An unusual tube-like circuit: soft, long-tailed clipping with one well-voiced Tone. Low to medium gain with a lot of feel.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Shift | Original, Bright, Middle | Changes the voicing of the tone control. |

Parts: In nF, Couple nF, Gain ohm, Tail k, Load k, Treble nF, Bass nF, hFE, Supply V.

Starting points: Soft edge; Rounded lead; Lean and bright.

### Sustainer

*Fuzz with long sustain. Circuit model. Load about 28 %.*

The violin-like sustainer in eight builds, each also with flat mids. The early ones are clear or smooth, the Export builds dark and bassy, the Reissue scooped and big.

| Knob | Range | What it does |
|---|---|---|
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Early 70s, Mid 70s, Mid 70s B, Late 70s, Export 1, Export 2, Export 3, Reissue, Early flat, Mid flat, Mid B flat, Late flat, Exp. 1 flat, Exp. 2 flat, Exp. 3 flat, Reissue flat | Which build of the pedal: changes all its parts at once. |
| Diodes 1 | As built, Silicon, Germanium, Red LED, Schottky, None | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diodes 2 | As built, Silicon, Germanium, Red LED, Schottky, None | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Clip nF, Couple nF, HiCut pF, Emit ohm, R18 k, C10 nF, C11 nF, Gate k, Supply V.

Starting points: Mid 70s lead; Singing; Export, bass; Early, rhythm; Reissue wall.

### Swarm Fuzz

*1970s style, three modes. Circuit model. Load about 14 %.*

Buzz scoops the mids for a buzzing wall of sound, Warm is fuller, Boost is its first transistor alone as a treble booster. Mids fills the scoop.

| Knob | Range | What it does |
|---|---|---|
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Mids | 0 to 100 | How much of the scooped middle comes back. |
| Version | Standard, Dark caps | Which build of the pedal: changes all its parts at once. |
| Mode | Buzz, Warm, Boost | Which way it works. |

Parts: In nF, Dark nF, Dark 2 nF, Link nF, Notch nF, Bee nF, Boost nF, Load k, Supply V.

Starting points: Swarm of bees; Warm lead; Buzz, mids back; Treble boost.

### Sweet Drive

*Low-gain, touch-sensitive. Circuit model. Load about 11 %.*

Sweet, low-gain and touch-sensitive. Nature goes from dark and round to bright and tight. Bass is the version for bass guitar.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Nature | 0 to 100 | From dark and round to bright and tight. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | First, Second, Third, Bass | Which build of the pedal: changes all its parts at once. |
| Mode | Treble boost, Treble cut | Which way it works. |
| Low | Stock, Less, More | The lows. |
| Diodes 1 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diodes 2 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Gain k, Feed nF, JFET nF, Source k, Bypass nF, Treble nF, Supply V.

Starting points: Sweet and low; Bright chime; Sweet lead; Bass guitar.

### Switch Oct

*Fuzz with a switched octave. Circuit model. Load about 20 %.*

Octave fuzz with a switch: plain it is a thick fuzz, with Octave on a screaming upper octave above the 12th fret.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Version | Late red, Early blue | Which build of the pedal: changes all its parts at once. |
| Octave | Off, On | The octave: on, or how strong. |
| Mid | Stock, Some, More | The mids. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Treble nF, Bass nF, hFE, Source k, Supply V.

Starting points: Octave lead, neck pickup; Plain fuzz; Mids filled in.

### Thin Fuzz

*Scooped, buzzing fuzz. Circuit model. Load about 7 %.*

Thin, buzzing, scooped: the spluttering fuzz of 1960s garage and later noise-pop records.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Fuzz | 0 to 100 | How much fuzz. Many fuzzes sound best near the top, with the guitar's volume as the real control. |
| Scoop | 0 to 100 | How deep the hole in the mids is. |

Parts: In nF, Tame pF, Link nF, Out nF, Clean nF, Scoop nF, hFE, Source k, Supply V.

Starting points: Thin buzz; More body; Low fuzz.

### Three Mode

*Overdrive, three modes. Circuit model. Load about 8 %.*

An open overdrive with three modes: Vintage, flat mids, and Comp-cut, which removes the clipping for a clear, loud boost.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Version | First, MOSFET, LED | Which build of the pedal: changes all its parts at once. |
| Mode | Vintage, Flat mids, Comp-cut | Which way it works. |
| Diode up | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diode dn | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Gain k, Gain nF, Cut pF, Drive k, Tone nF, Mids k, Supply V.

Starting points: Vintage rhythm; Flat mids; Comp cut, open; MOSFET lead.

### Three MOS

*Three MOSFET stages. Circuit model. Load about 10 %.*

Three MOSFET stages that behave like an amp with everything on ten, cleaning up from the guitar's volume.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Hi gain | Off, On | A second gain range. |
| Sub | None, Some, Full | More bass, or a voice an octave below. |

Parts: In nF, Bright pF, Link nF, Out nF, Bass nF, Treble nF, Smooth nF, Supply V.

Starting points: Cranked; Bottom end; Hi gain.

### Tight Gain

*High gain with cut lows. Circuit model. Load about 11 %.*

High gain with the lows cut before the distortion, so palm mutes stay tight. Turn Tight down for a fatter, looser sound.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tight | 0 to 100 | Cuts lows before the distortion. |
| Diode 1 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Diode 2 | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Tight nF, Bite nF, Cut 1 pF, Cut 2 pF, Smooth nF, Bright nF, Scoop nF, Supply V.

Starting points: Tight metal rhythm; Loose and big; Boost before a high-gain amp.

### Touch Amp

*Low gain, acts like an amp. Circuit model. Load about 16 %.*

Low-gain, open and dynamic. Plays like an amp turned up a bit; cleans up from the guitar. Seven builds, single and doubled.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Version | Modern, Modern hi, Early, Late, Double, Double hi, Single | Which build of the pedal: changes all its parts at once. |
| Presence | 0 to 100 | The very top, above Treble. |
| Soft D + | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Soft D - | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |
| Hard D | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: Min k, Clip ohm, Cut pF, Bass nF, Tone nF, Boost ohm, Supply V.

Starting points: Always on; Boosted lead; Late rhythm; Double, pushed; Single, high gain feel.

### Trafo Octave

*Octave fuzz with a transformer. Circuit model. Load about 11 %.*

Octave-up fuzz with a transformer, as on late-1960s records. Neck pickup, high up the neck, tone rolled off: the octave sings.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Mode | Octave, Fuzz, Clean fuzz | Which way it works. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Treble pF, Cut nF, Bass uF, Trafo H, hFE, Source k, Supply V.

Starting points: Octave lead; Neck pickup, clearest octave; Half the splitter, fuzz; Plain fuzz.

### True Drive

*Keeps the amp's own sound. Circuit model. Load about 4 %.*

The amp's own sound, only more of it, with Presence for bite. The Squeezed mode compresses sooner.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Presence | 0 to 100 | The very top, above Treble. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Version | Open, Modified | Which build of the pedal: changes all its parts at once. |
| Mode | Open, Squeezed | Which way it works. |
| XLF | Off, On | Lets extra low frequencies through. |

Parts: In nF, Gain ohm, Low uF, Cut pF, Presnc nF, Smooth nF, Supply V.

Starting points: Clean lift; Rhythm, open; Loud amp; Squeezed.

### Tube Stage

*Tube stage behind an op-amp. Circuit model. Load about 12 %.*

A tube on low voltage behind an op-amp. Thick, long, singing leads with a wide tone control.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Hi | 0 to 100 | The highs. |
| Lo | 0 to 100 | The lows. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |

Parts: Bias k, In nF, Tube nF, Smooth pF, Gain ohm, Plate 1 k, Plate 2 k, Supply V.

Starting points: Warm edge; Singing lead; Low plate, starved.

### Turbo Drive

*Two overdrive stages in a row. Circuit model. Load about 12 %.*

Two stages driven one after the other, more gain than most overdrives and slightly compressed. Its turbo channel.

| Knob | Range | What it does |
|---|---|---|
| Level | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |

Parts: In nF, Gain k, Low nF, Tight nF, Second k, Low 2 nF, Smooth nF, Drive V, Supply V.

Starting points: Edge of breakup; Turbo rhythm; Turbo lead.

### Two Below

*Fuzz with an octave below. Own design. Load about 1 %.*

Fuzz with a square wave one or two octaves below; both hold, then stutter and sink as the note dies. One note at a time, neck pickup.

| Knob | Range | What it does |
|---|---|---|
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Octave | 1 to 2 | The octave: on, or how strong. |
| Hold | 0 to 100 | How long both voices last after the pick, 50 as designed. |
| Track | 0 to 100 | The filter in front: lower steadies low notes, higher lets high ones through, 50 as designed. |
| Follow | 0 to 100 | Makes the sound follow the note's strength instead of holding one level. |
| Tone | 0 to 100 | Darker to the left, brighter to the right, 50 as designed. |
| Body | 0 to 100 | How much bass comes through, 50 as designed. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Half and half; Low voice, one octave; All low.

### Vocal Drive

*Smooth, vocal overdrive. Circuit model. Load about 6 %.*

A smooth, vocal overdrive for singing leads. Voice sets how much low end is driven; lower is thicker.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Voice | 0 to 100 | Which amp, or which voicing. |
| Version | Standard, Germanium | Which build of the pedal: changes all its parts at once. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Voice nF, Cut pF, Tone nF, Gain k, Voice k, Supply V.

Starting points: Soft and vocal; Singing; Bass guitar or neck pickup, tight; Germanium version.

### Vowel Drive

*Sharp filter, hard clipping. Circuit model. Load about 10 %.*

A sharp filter that is always on, straight into heavy clipping. EQ chooses the vowel. For special parts, not all night.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| EQ | 0 to 100 | Where the filter sits, from about 130 to 900 Hz. |
| Distortion | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Filter nF, Peak k, Gain k, Link nF, Supply V.

Starting points: Vowel lead; Low and thick; Radio.

### Wall Fuzz

*Sustaining fuzz with op-amps. Circuit model. Load about 10 %.*

A sustaining fuzz made with op-amps, loud in the mids and brutal: the wall of guitars of the early 1990s.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Tone Byp | Off, On | On: the tone control is out, all mids are back. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In nF, Gain k, Smooth pF, Low nF, High nF, Scoop k, Source k, Supply V.

Starting points: Wall of guitars; Doom rhythm; Tone bypassed, mids in; Lower sustain.

### Wide Fuzz

*Octave-up fuzz with two voices. Circuit model. Load about 17 %.*

The big octave-up fuzz with two voices: full, or scooped and tearing. Two notes together growl against each other.

| Knob | Range | What it does |
|---|---|---|
| Balance | 0 to 100 | The balance between the two halves of the sound. |
| Expander | 0 to 100 | How much fuzz. |
| Version | Standard, Later | Which build of the pedal: changes all its parts at once. |
| Tone | Full, Scooped | Darker to the left, brighter to the right. |
| Octave | 0 to 100 | The octave: on, or how strong. |
| Diodes | As built, Silicon, Germanium, Red LED, Schottky, None, Two silicon, MOSFET + Ge | What does the clipping. Each kind changes how soon and how hard it clips. |

Parts: In uF, Tame nF, Scoop nF, Treble nF, hFE 1-3, hFE 4-5, Source k, Supply V.

Starting points: Scooped octave; Full and nasty; Less octave.

## AMP: amplifiers

### Brit Amps

*Six voices, dry to modern. Learned from recordings. Load about 16 %.*

British heads from the seventies to modern ones.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Input | -20 to 20 | How hard the amp's input is hit. |
| Bass | 0 to 100 | The lows. |
| Middle | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Presence | 0 to 100 | The very top, above Treble. |
| Depth | 0 to 100 | The deep lows of the power amplifier: weight and thump. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

| Voice | Sound |
|---|---|
| 70s master low | A master volume head of 1976 with little gain: open and dry. |
| 70s master more | The same head with more gain. |
| 80s master | A 50 watt master volume head of 1982. |
| 70s thick | A big head of 1975, thick and fuzzy. |
| Modern drive | The first drive channel of a modern British head. |
| Modern gain | A modern British head, learned from recordings at seven positions of its Gain knob: this Gain is the amplifier's own. |

### Captures

*Plays amplifier captures. Learned from recordings. Load about 18 %.*

Plays amplifier captures in the open NAM format: ten places of your own, for A2 files as they are (about 35 % CPU) or lighter converted ones, and those that are built in. The knobs behind it are flat at their middle.

| Knob | Range | What it does |
|---|---|---|
| Capture | 1 to 34 | Which capture plays: 1 to 10 are yours, the others are built in. |
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Input | -20 to 20 | How hard the amp's input is hit. |
| Bass | 0 to 100 | The lows. |
| Middle | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Presence | 0 to 100 | The very top, above Treble. |
| Depth | 0 to 100 | The deep lows of the power amplifier: weight and thump. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

Places 1 to 10 are for your own.

| Place | Capture | Sound |
|---|---|---|
| 11 | Rack rock 2 | Tube rack preamp: a second setting of Rack rock. |
| 12 | Rack solo A | Tube rack preamp, set for fast solos. |
| 13 | Rack solo B | Another solo setting of it. |
| 14 | Rack crunch | Another tube rack preamp, its rhythm side. |
| 15 | Warm clean bright | The clean side of a small singing head, bright and pushed. |
| 16 | Warm clean push | The same clean side in its rock setting, pushed. |
| 17 | Warm clean mids | The same with more middle. |
| 18 | Polished cln bright | Wide clean of a modern combo, bright. |
| 19 | Polished ld bright | The lead side of that combo, bright. |
| 20 | Fluid clean A | Tube preamp, clean. |
| 21 | Fluid clean B | A second clean setting of it. |
| 22 | Fluid drive A | The same preamp, drive. |
| 23 | Fluid drive B | A second drive setting of it. |

### Clean Amps

*Five voices, clean to the edge. Learned from recordings. Load about 16 %.*

Clean amplifiers: a big head, an American on the edge, solid state, a modern head, a bass head.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Input | -20 to 20 | How hard the amp's input is hit. |
| Bass | 0 to 100 | The lows. |
| Middle | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Presence | 0 to 100 | The very top, above Treble. |
| Depth | 0 to 100 | The deep lows of the power amplifier: weight and thump. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

| Voice | Sound |
|---|---|
| Big clean | The clean channel of a big high gain head: wide and firm. |
| Edge clean | A boutique take on the big American clean, on the edge of breakup. |
| Solid clean | A solid-state combo: clear and flat, for chorus and pedals. Its own chorus is not in it. |
| Modern clean | The clean channel of a modern multi-channel head, fat and bold. |
| Bass head | A tube bass head of the seventies. |

### Club Amps

*Two hand-built heads, eight voices. Learned from recordings. Load about 16 %.*

A wide Italian head and a hand-built one of the classic British kind, each from clean to lead.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Input | -20 to 20 | How hard the amp's input is hit. |
| Bass | 0 to 100 | The lows. |
| Middle | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Presence | 0 to 100 | The very top, above Treble. |
| Depth | 0 to 100 | The deep lows of the power amplifier: weight and thump. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

| Voice | Sound |
|---|---|
| Wide clean | An Italian head: very wide, bright clean. |
| Wide crunch | The same head: crunch. |
| Wide lead | The same head: dense lead. |
| Dusk clean | A hand-built head of the classic British kind: clean to the edge. |
| Dusk edge | The same head on the edge of breakup. |
| Dusk crunch | The same head: crunch. |
| Dusk drive | The same head: driven hard. |
| Dusk lead | The same head: all the way up. |

### Combo Amps

*Three small amplifiers. Learned from recordings. Load about 16 %.*

Small amplifiers that give early: two of class A and an American combo all the way up.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Input | -20 to 20 | How hard the amp's input is hit. |
| Bass | 0 to 100 | The lows. |
| Middle | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Presence | 0 to 100 | The very top, above Treble. |
| Depth | 0 to 100 | The deep lows of the power amplifier: weight and thump. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

| Voice | Sound |
|---|---|
| Little class A | A small boutique class A head: chime that gives early. |
| Chime combo | A small class A combo, driven. |
| Small American | A small American combo, all the way up. |

### Lead Amps

*Six voices, smooth to tight. Learned from recordings. Load about 16 %.*

From smooth overdrive to dry, tight high gain.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Input | -20 to 20 | How hard the amp's input is hit. |
| Bass | 0 to 100 | The lows. |
| Middle | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Presence | 0 to 100 | The very top, above Treble. |
| Depth | 0 to 100 | The deep lows of the power amplifier: weight and thump. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

| Voice | Sound |
|---|---|
| Smooth lead | Smooth, singing overdrive of a boutique head. |
| Edge pushed | The boutique American of Edge clean, pushed. |
| Singing crunch | The crunch side of a big high gain head. Turn Gain down and it cleans up. |
| Classic high | The lead channel of that head: classic high gain. |
| German high | A German three-channel head: dense high gain. |
| Dry and tight | A dry, tight 120 watt head: every note stands apart. |

### Modern Amps

*Two modern heads, seven voices. Learned from recordings. Load about 16 %.*

Two modern boutique heads, each from clean to high gain.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Input | -20 to 20 | How hard the amp's input is hit. |
| Bass | 0 to 100 | The lows. |
| Middle | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Presence | 0 to 100 | The very top, above Treble. |
| Depth | 0 to 100 | The deep lows of the power amplifier: weight and thump. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

| Voice | Sound |
|---|---|
| Stage clean | A modern boutique head, clean, breaking up when hit hard. |
| Stage crunch | The same head: crunch. |
| Stage high | The same head: high gain, dark top. |
| Stage lead | The same head: lead, lean lows. |
| Night clean | A modern German head, clean and bright. |
| Night crunch | The same head: crunch with lean lows. |
| Night high | The same head: high gain with full lows. |

### Studio Amps

*Ten voices of the author's own. Learned from recordings. Load about 12 %.*

Ten amplifier and preamp voices, clean to modern lead, learned from recordings of the author's own equipment.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Input | -20 to 20 | How hard the amp's input is hit. |
| Bass | 0 to 100 | The lows. |
| Middle | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Presence | 0 to 100 | The very top, above Treble. |
| Depth | 0 to 100 | The deep lows of the power amplifier: weight and thump. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

| Voice | Sound |
|---|---|
| Polished cln | Wide and polished clean. |
| Polished lead | Tight, dense and modern. |
| Warm clean | Warm and full, with a little hair. |
| Warm lead | Thick, singing lead of the same amplifier. |
| Lunchbox raw | The other channel: brighter and rawer. |
| Lunchbox fat | A small head on its fat channel: thick, midrange-heavy crunch. |
| Rack clean | A tube rack preamp's clean side: bright and hi-fi, good for guitar and bass. |
| Rack rock | A tube rack preamp: glossy, compressed rock lead. |
| Rack lead | A tube rack preamp: polished late-1980s tone. |
| Fluid lead | Smooth, fluid lead with a soft attack. |

### Triple Amps

*Six voices of one head. Learned from recordings. Load about 16 %.*

A German head with three amplifiers in one, each at two settings, clean to high gain.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Input | -20 to 20 | How hard the amp's input is hit. |
| Bass | 0 to 100 | The lows. |
| Middle | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Presence | 0 to 100 | The very top, above Treble. |
| Depth | 0 to 100 | The deep lows of the power amplifier: weight and thump. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

| Voice | Sound |
|---|---|
| Triple clean | A German head with three amplifiers in one, first setting: clean and wide. |
| Triple warm | Second setting: clean with some hair. |
| Triple crunch | Third setting: bright crunch. |
| Triple drive | Fourth setting: full drive. |
| Triple lead | Fifth setting: the most gain of the six. |
| Triple tight | Sixth setting: high gain with less grit than Triple lead. |

## NR: noise

### Band Gate

*Three gates for three bands. Own design. Load about 3 %.*

Lows, mids and highs each have a gate of their own: hiss is gone while a low note still rings, and the ends of notes are not chopped. Thresh moves all three; higher Low, Mid or High closes that band sooner.

| Knob | Range | What it does |
|---|---|---|
| Thresh | -90 to 0 | The level at which it starts to act. |
| Release | 5 to 2000 | How quickly it lets go. |
| Range | -90 to 0 | How far it reaches. |
| Low | 0 to 100 | Moves the lows' threshold; higher closes sooner. |
| Mid | 0 to 100 | Moves the mids' threshold; higher closes sooner. |
| High | 0 to 100 | Moves the highs' threshold; higher closes sooner. |
| Split 1 | 60 to 800 | Where the lows end. |
| Split 2 | 1000 to 8000 | Where the highs begin. |
| Hold | 0 to 500 | On: keeps what is there. Made for a footswitch. |
| Key | Guitar, Block input, Louder one | The key of the song, or what the effect listens to. |

Starting points: Long notes stay; Tight; Only the hiss.

### Gate

*Noise gate. Own design. Load about 1 %.*

Closes when you stop playing. Low threshold for a natural end, fast release for tight metal rhythm. Key lets it listen to the clean guitar, so it opens exactly with your picking.

| Knob | Range | What it does |
|---|---|---|
| Thresh | -80 to 0 | The level at which it starts to act. |
| Release | 5 to 2000 | How quickly it lets go. |
| Range | -90 to 0 | How far it reaches. |
| Hyst | 0 to 20 | How far below the opening level it closes: against chattering. |
| Attack | 0.1 to 50 | How quickly it reacts to a new note. |
| Hold | 0 to 500 | On: keeps what is there. Made for a footswitch. |
| Adapt | 0 to 100 | Lets the threshold follow the noise it hears. |
| Low cut | 0 to 500 | Takes lows out. |
| High cut | 1000 to 20000 | Takes highs out. |
| Key | Guitar, Block input, Louder one | The key of the song, or what the effect listens to. |

Parts: Expand.

Starting points: Single-coil hum; High gain, tight stops; Gentle, nothing cut off.

### Hiss Filter

*Filter that closes over hiss. Own design. Load about 1 %.*

Not an effect but a cleaner: closes a filter over the hiss as notes die, instead of chopping their ends. Model 0 follows the level, model 1 only the treble in your playing. Put it behind high gain.

| Knob | Range | What it does |
|---|---|---|
| Thresh | -80 to -10 | The level at which it starts to act. |
| Filter | 0 to 100 | Which kind of filter, or how far it closes. |
| Range | 0 to 60 | How far it reaches. |
| Release | 20 to 2000 | How quickly it lets go. |
| Key | Input, Here | The key of the song, or what the effect listens to. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Model | By level, By treble | Which of the models inside. |

Starting points: Behind high gain; Gentle; Filter only; By treble.

### Hum Out

*Learns and removes hum. Own design. Load about 4 %.*

Learns the hum and buzz of your pickups while you are quiet and subtracts it while you play. It leaves the guitar alone and does nothing against hiss.

| Knob | Range | What it does |
|---|---|---|
| Mains | 50 Hz, 60 Hz | The mains frequency where you are: 60 Hz in North America, 50 Hz in Europe. |
| Amount | 0 to 100 | How much of the effect. |
| Partials | 1 to 40 | How many multiples of the hum are taken out. |
| Learn | 50 to 2000 | How fast it learns the hum. |
| Sens | -80 to -20 | How easily your playing sets it off. |
| Guard | 0 to 100 | How careful it is not to touch the guitar. |

Starting points: 60 Hz, normal; 50 Hz; Strong buzz, dimmer lamps.

### One Gate

*Tight gate, one main knob. Own design. Load about 0 %.*

For high gain: turn Thresh until the noise is gone. A ringing string fades by itself, a muted one is cut at once. Works behind the amplifier, because it listens to the clean guitar.

| Knob | Range | What it does |
|---|---|---|
| Thresh | -90 to 0 | The level at which it starts to act. |
| Steep | 1 to 10 | How hard it pushes down below Thresh. |
| Range | -90 to 0 | How far it reaches. |
| Ring | 20 to 1000 | The longest fade of a ringing string. |
| Key | Guitar, Block input, Louder one | The key of the song, or what the effect listens to. |

Starting points: High gain; Very tight; Gentle.

## CAB: cabinets

### Cab

*Speaker cabinet. Impulse responses. Load about 2 %.*

Every cabinet with the same controls: a second cabinet to blend in, speaker resonance, cone breakup, microphone distance and cuts. All are equally loud, so you compare sound and not level.

| Knob | Range | What it does |
|---|---|---|
| Low Cut | 20 to 500 | Takes lows out of the effect. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Cab B | 0 to 70 | A second cabinet, by its number, to blend in. |
| Blend | 0 to 100 | How much of the second cabinet is heard. |
| Distance | 0 to 100 | How far away the microphones stand. |
| Res Hz | 50 to 200 | Where the speaker resonates. |
| High Cut | 2000 to 20000 | Takes highs out of the effect. |
| Resonance | -12 to 12 | How strong the resonance is. |
| Breakup | 0 to 100 | How far the speaker is driven to its limits, whatever the level of the amplifier. |
| Open Back | 0 to 100 | From a closed box to an open one: less deep bass, a fuller low middle. |

| Place | Cabinet | Speakers | Sound |
|---|---|---|---|
| 1 | 1x10 open | 1x10 | Guitar cabinet, 1x10, open back. Synthesized. By Darwin's Cat. |
| 2 | Shack 1x10 | 1x10 | Guitar cabinet, 1x10, open back. Synthesized. By Darwin's Cat. |
| 3 | 1x12 ported | 1x12 | Guitar cabinet, 1x12, ported. Synthesized. By Darwin's Cat. |
| 4 | Basement 1x12 | 1x12 | Guitar cabinet, 1x12, open back. Synthesized. By Darwin's Cat. |
| 5 | Fanzine 1x12 | 1x12 | Guitar cabinet, 1x12, open back. Synthesized. By Darwin's Cat. |
| 6 | Gravel 1x12 | 1x12 | Guitar cabinet, 1x12, half open back. Synthesized. By Darwin's Cat. |
| 7 | Soul 1x12 | 1x12 | Guitar cabinet, 1x12, open back. Synthesized. By Darwin's Cat. |
| 8 | 2x10 closed | 2x10 | Guitar cabinet, 2x10, closed back. Synthesized. By Darwin's Cat. |
| 9 | Bark 2x10 | 2x10 | Guitar cabinet, 2x10, open back. Synthesized. By Darwin's Cat. |
| 10 | DIY 2x10 | 2x10 | Guitar cabinet, 2x10, open back. Synthesized. By Darwin's Cat. |
| 11 | Harp 2x10 | 2x10 | Guitar cabinet, 2x10, open back. Synthesized. By Darwin's Cat. |
| 12 | Blaze 2x12 | 2x12 | Guitar cabinet, 2x12, open back. Synthesized. By Darwin's Cat. |
| 13 | Delta 2x12 | 2x12 | Guitar cabinet, 2x12, half open back. Synthesized. By Darwin's Cat. |
| 14 | Fang 2x12 | 2x12 | Guitar cabinet, 2x12, closed back. Synthesized. By Darwin's Cat. |
| 15 | Helix 2x12 | 2x12 | Guitar cabinet, 2x12, closed back. Synthesized. By Darwin's Cat. |
| 16 | Mojo 2x12 | 2x12 | Guitar cabinet, 2x12, closed back. Synthesized. By Darwin's Cat. |
| 17 | Quake 2x12 | 2x12 | Guitar cabinet, 2x12, ported. Synthesized. By Darwin's Cat. |
| 18 | Slide 2x12 | 2x12 | Guitar cabinet, 2x12, open back. Synthesized. By Darwin's Cat. |
| 19 | Snarl 2x12 | 2x12 | Guitar cabinet, 2x12, half open back. Synthesized. By Darwin's Cat. |
| 20 | 4x10 open | 4x10 | Guitar cabinet, 4x10, open back. Synthesized. By Darwin's Cat. |
| 21 | Haymaker 4x10 | 4x10 | Guitar cabinet, 4x10, closed back. Synthesized. By Darwin's Cat. |
| 22 | Juke 4x10 | 4x10 | Guitar cabinet, 4x10, open back. Synthesized. By Darwin's Cat. |
| 23 | Pogo 4x10 | 4x10 | Guitar cabinet, 4x10, open back. Synthesized. By Darwin's Cat. |
| 24 | 4x12 half | 4x12 | Guitar cabinet, 4x12, half open back. Synthesized. By Darwin's Cat. |
| 25 | Arcs 4x12 | 4x12 | Guitar cabinet, 4x12, closed back. Synthesized. By Darwin's Cat. |
| 26 | Belt 4x12 | 4x12 | Guitar cabinet, 4x12, open back. Synthesized. By Darwin's Cat. |
| 27 | Burn 4x12 | 4x12 | Guitar cabinet, 4x12, closed back. Synthesized. By Darwin's Cat. |
| 28 | Grit 4x12 | 4x12 | Guitar cabinet, 4x12, half open back. Synthesized. By Darwin's Cat. |
| 29 | Moonbow 4x12 | 4x12 | Guitar cabinet, 4x12, open back. Synthesized. By Darwin's Cat. |
| 30 | Prism 4x12 | 4x12 | Guitar cabinet, 4x12, closed back. Synthesized. By Darwin's Cat. |
| 31 | Rebel 4x12 | 4x12 | Guitar cabinet, 4x12, closed back. Synthesized. By Darwin's Cat. |
| 32 | Shine 4x12 | 4x12 | Guitar cabinet, 4x12, closed back. Synthesized. By Darwin's Cat. |
| 33 | String 4x12 | 4x12 | Guitar cabinet, 4x12, closed back. Synthesized. By Darwin's Cat. |
| 34 | Tale 4x12 | 4x12 | Guitar cabinet, 4x12, closed back. Synthesized. By Darwin's Cat. |
| 35 | Texas 4x12 | 4x12 | Guitar cabinet, 4x12, closed back. Synthesized. By Darwin's Cat. |
| 36 | Bass 1x12 open | 1x12 | Bass cabinet, 1x12, open back. Synthesized. By Darwin's Cat. |
| 37 | Extended 1x15 | 1x15 | Bass cabinet, 1x15, ported, with a horn. Synthesized. By Darwin's Cat. |
| 38 | Pit 1x15 | 1x15 | Bass cabinet, 1x15, ported, with a horn. Synthesized. By Darwin's Cat. |
| 39 | Sludge 1x15 | 1x15 | Bass cabinet, 1x15, closed back, with a horn. Synthesized. By Darwin's Cat. |
| 40 | Thump 1x15 | 1x15 | Bass cabinet, 1x15, ported. Synthesized. By Darwin's Cat. |
| 41 | Bite 2x10 | 2x10 | Bass cabinet, 2x10, closed back, with a horn. Synthesized. By Darwin's Cat. |
| 42 | Gutter 2x10 | 2x10 | Bass cabinet, 2x10, closed back. Synthesized. By Darwin's Cat. |
| 43 | Bayou 2x12 | 2x12 | Bass cabinet, 2x12, open back. Synthesized. By Darwin's Cat. |
| 44 | Warm 2x12 | 2x12 | Bass cabinet, 2x12, ported, with a horn. Synthesized. By Darwin's Cat. |
| 45 | Rambler 2x15 | 2x15 | Bass cabinet, 2x15, closed back. Synthesized. By Darwin's Cat. |
| 46 | Titan 2x15 | 2x15 | Bass cabinet, 2x15, closed back, with a horn. Synthesized. By Darwin's Cat. |
| 47 | Bass 4x6 ported | 4x6 | Bass cabinet, 4x6, ported, with a horn. Synthesized. By Darwin's Cat. |
| 48 | Box 4x6 | 4x6 | Bass cabinet, 4x6, ported. Synthesized. By Darwin's Cat. |
| 49 | Crunch 4x10 | 4x10 | Bass cabinet, 4x10, closed back, with a horn. Synthesized. By Darwin's Cat. |
| 50 | Maxwell 4x10 | 4x10 | Bass cabinet, 4x10, closed back. Synthesized. By Darwin's Cat. |
| 51 | Sheen 4x10 | 4x10 | Bass cabinet, 4x10, closed back, with a horn. Synthesized. By Darwin's Cat. |
| 52 | Wall 6x10 | 6x10 | Bass cabinet, 6x10, ported, with a horn. Synthesized. By Darwin's Cat. |
| 53 | Bass 8x8 ported | 8x8 | Bass cabinet, 8x8, ported, with a horn. Synthesized. By Darwin's Cat. |
| 54 | Stack 8x10 | 8x10 | Bass cabinet, 8x10, closed back. Synthesized. By Darwin's Cat. |
| 55 | Steel 8x10 | 8x10 | Bass cabinet, 8x10, closed back, with a horn. Synthesized. By Darwin's Cat. |
| 56 | Real 4x12 A+B1 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker A and B. By Jester Dyne. |
| 57 | Real 4x12 A+B2 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker A and B. By Jester Dyne. |
| 58 | Real 4x12 A+C1 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker A and C. By Jester Dyne. |
| 59 | Real 4x12 A+C2 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker A and C. By Jester Dyne. |
| 60 | Real 4x12 A1 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker A. By Jester Dyne. |
| 61 | Real 4x12 A2 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker A. By Jester Dyne. |
| 62 | Real 4x12 A3 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker A. By Jester Dyne. |
| 63 | Real 4x12 A4 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker A. By Jester Dyne. |
| 64 | Real 4x12 B+C1 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker B and C. By Jester Dyne. |
| 65 | Real 4x12 B1 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker B. By Jester Dyne. |
| 66 | Real 4x12 B2 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker B. By Jester Dyne. |
| 67 | Real 4x12 B3 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker B. By Jester Dyne. |
| 68 | Real 4x12 B4 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker B. By Jester Dyne. |
| 69 | Real 4x12 C1 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker C. By Jester Dyne. |
| 70 | Real 4x12 C2 | 4x12 | Recorded: an oversized closed 4x12 made for metal, speaker C. By Jester Dyne. |

## EQ: equalizers

### Bass EQ

*Eight bands made for bass. Own design. Load about 2 %.*

A graphic equalizer with its bands where a bass lives, from the low B at 31 Hz up. Low Cut takes away what only moves the speaker. Good for baritone and seven strings too.

| Knob | Range | What it does |
|---|---|---|
| 31 Hz | -15 to 15 | Lift or cut around 31 Hz, the low B. |
| 62 Hz | -15 to 15 | Lift or cut around 62 Hz. |
| 125 Hz | -15 to 15 | Lift or cut around 125 Hz. |
| 250 Hz | -15 to 15 | Lift or cut around 250 Hz, where mud lives. |
| 500 Hz | -15 to 15 | Lift or cut around 500 Hz. |
| 1 kHz | -15 to 15 | Lift or cut around 1 kHz, where a bass is heard on small speakers. |
| 2.5 kHz | -15 to 15 | Lift or cut around 2.5 kHz: finger and pick noise. |
| 6.3 kHz | -15 to 15 | Lift or cut from about 6 kHz up. |
| Low Cut | 10 to 120 | Takes lows out of the effect. |
| Level | -15 to 15 | Loudness at the end of this effect. |

Starting points: Round and deep; Modern scoop; Cut through.

### Cuts

*Low cut and high cut, steep. Own design. Load about 1 %.*

Only a low cut and a high cut, but proper ones, up to 48 dB per octave. Tightens lows, takes the fizz off a drive, or makes a telephone. Bump lifts the edge.

| Knob | Range | What it does |
|---|---|---|
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 500 to 20000 | Takes highs out of the effect. |
| Slope L | 12 dB, 24 dB, 48 dB | How steep the low cut is. |
| Slope H | 12 dB, 24 dB, 48 dB | How steep the high cut is. |
| Bump L | 0 to 100 | Lifts the edge of the low cut. |
| Bump H | 0 to 100 | Lifts the edge of the high cut. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Level | -15 to 15 | Loudness at the end of this effect. |

Starting points: Tight and dark; Take the fizz off; Gentle; Telephone.

### Dyn EQ

*EQ that follows your playing. Own design. Load about 1 %.*

A band that only moves when you play into it: tames a boomy note or a harsh pick attack without dulling the rest.

| Knob | Range | What it does |
|---|---|---|
| Freq | 40 to 2000 | The frequency it works at. |
| Q | 0.4 to 10 | How narrow the band is: higher is narrower. |
| Thresh | -60 to 0 | The level at which it starts to act. |
| Range | -15 to 15 | How far it reaches. |
| Attack | 1 to 100 | How quickly it reacts to a new note. |
| Release | 20 to 1000 | How quickly it lets go. |
| Level | -15 to 15 | Loudness at the end of this effect. |

Starting points: Palm-mute boom; Harsh when loud; Low notes louder.

### EQ

*5-band graphic EQ. Own design. Load about 1 %.*

Five bands at guitar frequencies plus volume. The quick fix.

| Knob | Range | What it does |
|---|---|---|
| 125Hz | -50 to 50 | Cut or boost around 125Hz. |
| 400Hz | -50 to 50 | Cut or boost around 400Hz. |
| 800Hz | -50 to 50 | Cut or boost around 800Hz. |
| 1.6kHz | -50 to 50 | Cut or boost around 1.6kHz. |
| 4kHz | -50 to 50 | Cut or boost around 4kHz. |
| Volume | 0 to 100 | Loudness at the end of this effect. |

Starting points: Mid push; Scooped; Bright.

### GEQ-10

*10-band graphic EQ. Own design. Load about 2 %.*

Ten bands from 41 Hz to 8 kHz, enough for bass and guitar.

| Knob | Range | What it does |
|---|---|---|
| 41Hz | -15 to 15 | Cut or boost around 41Hz. |
| 62Hz | -15 to 15 | Cut or boost around 62Hz. |
| 82Hz | -15 to 15 | Cut or boost around 82Hz. |
| 125Hz | -15 to 15 | Cut or boost around 125Hz. |
| 250Hz | -15 to 15 | Cut or boost around 250Hz. |
| 500Hz | -15 to 15 | Cut or boost around 500Hz. |
| 1kHz | -15 to 15 | Cut or boost around 1kHz. |
| 2kHz | -15 to 15 | Cut or boost around 2kHz. |
| 4kHz | -15 to 15 | Cut or boost around 4kHz. |
| 8kHz | -15 to 15 | Cut or boost around 8kHz. |
| Level | -15 to 15 | Loudness at the end of this effect. |
| Mode | 0 to 1 | Which way it works. |

Starting points: Low tuning, tight; Mid push; Fizz down.

### GEQ-3

*3-band graphic EQ. Own design. Load about 0 %.*

Low, mid and high for guitar and bass.

| Knob | Range | What it does |
|---|---|---|
| Low | -15 to 15 | The lows. |
| 750Hz | -15 to 15 | Cut or boost around 750Hz. |
| 3.2kHz | -15 to 15 | Cut or boost around 3.2kHz. |
| Level | -15 to 15 | Loudness at the end of this effect. |
| Mode | 0 to 1 | Which way it works. |
| Low Str | 30 to 110 | The pitch of your lowest string: the bottom band follows it. |

Starting points: Tight and present; Warm; Solo lift.

### GEQ-5

*5-band graphic EQ. Own design. Load about 1 %.*

Five bands with the lowest set to your lowest string.

| Knob | Range | What it does |
|---|---|---|
| Low | -15 to 15 | The lows. |
| 300Hz | -15 to 15 | Cut or boost around 300Hz. |
| 800Hz | -15 to 15 | Cut or boost around 800Hz. |
| 2.5kHz | -15 to 15 | Cut or boost around 2.5kHz. |
| 6kHz | -15 to 15 | Cut or boost around 6kHz. |
| Level | -15 to 15 | Loudness at the end of this effect. |
| Mode | 0 to 1 | Which way it works. |
| Low Str | 30 to 110 | The pitch of your lowest string: the bottom band follows it. |

Starting points: Cut through the band; Scooped; Less fizz.

### GEQ-5V

*5 bands, amp-style sliders. After a classic design. Load about 1 %.*

Five sliders as on some American-style high-gain amps. Pull the middle down for the well-known V.

| Knob | Range | What it does |
|---|---|---|
| 80Hz | -12 to 12 | Cut or boost around 80Hz. |
| 240Hz | -12 to 12 | Cut or boost around 240Hz. |
| 750Hz | -12 to 12 | Cut or boost around 750Hz. |
| 2.2kHz | -12 to 12 | Cut or boost around 2.2kHz. |
| 6.6kHz | -12 to 12 | Cut or boost around 6.6kHz. |
| Level | -15 to 15 | Loudness at the end of this effect. |
| Mode | 0 to 1 | Which way it works. |

Starting points: Classic V; Shallow V; Mid lead.

### GEQ-7

*7-band graphic EQ. Own design. Load about 1 %.*

Seven bands named by what they do: fundamental and body first.

| Knob | Range | What it does |
|---|---|---|
| Fund | -15 to 15 | The lowest string's own note. |
| Body | -15 to 15 | How full the low mids are. |
| 300Hz | -15 to 15 | Cut or boost around 300Hz. |
| 750Hz | -15 to 15 | Cut or boost around 750Hz. |
| 1.6kHz | -15 to 15 | Cut or boost around 1.6kHz. |
| 3.2kHz | -15 to 15 | Cut or boost around 3.2kHz. |
| 6.4kHz | -15 to 15 | Cut or boost around 6.4kHz. |
| Level | -15 to 15 | Loudness at the end of this effect. |
| Mode | 0 to 1 | Which way it works. |
| Low Str | 30 to 110 | The pitch of your lowest string: the bottom band follows it. |

Starting points: Less mud; Mid push for leads; Bass guitar, definition.

### Passive EQ

*Studio EQ, coils and tubes. After a classic design. Load about 2 %.*

The studio equalizer with coils and tubes: big, smooth lows and silky highs. Boost and cut the lows together for weight without mud. Best after the cabinet.

| Knob | Range | What it does |
|---|---|---|
| Low Boost | 0 to 100 | Lifts the lows, up to 15 dB. |
| Low Cut | 0 to 100 | Lowers the lows, a little higher up than the boost. Both together: weight below, less mud above. |
| Low Freq | 20 Hz, 30 Hz, 60 Hz, 100 Hz | Where Contour ends. |
| High Boost | 0 to 100 | Lifts the highs around High Freq, up to 18 dB. |
| Width | 0 to 100 | How wide the high boost is. Wide is also gentler. |
| High Freq | 3 kHz, 4 kHz, 5 kHz, 8 kHz, 10 kHz, 12 kHz, 16 kHz | Where Process begins. |
| High Cut | 0 to 100 | Takes highs out of the effect. |
| Cut Freq | 5 kHz, 10 kHz, 20 kHz | Where High Cut begins. |
| Drive | 0 to 100 | How hard the tube amplifier is pushed; the level stays about the same. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Low-end trick; Air; Bite; Dark and round.

### PEQ-3

*3-band parametric EQ. Own design. Load about 0 %.*

Three bands that go where you want, as narrow as you want. For taking out one ugly resonance.

| Knob | Range | What it does |
|---|---|---|
| Freq 1 | 30 to 600 | The frequency it works at. |
| Gain 1 | -15 to 15 | Cut or boost of this band, in dB. |
| Q 1 | 0.4 to 10 | How narrow the band is: higher is narrower. |
| Freq 2 | 150 to 5000 | The frequency it works at. |
| Gain 2 | -15 to 15 | Cut or boost of this band, in dB. |
| Q 2 | 0.4 to 10 | How narrow the band is: higher is narrower. |
| Freq 3 | 1000 to 12000 | The frequency it works at. |
| Gain 3 | -15 to 15 | Cut or boost of this band, in dB. |
| Q 3 | 0.4 to 10 | How narrow the band is: higher is narrower. |
| Level | -15 to 15 | Loudness at the end of this effect. |

Starting points: Mud cut; Tame harshness; Solo bump.

### PEQ-5

*5-band parametric EQ. Own design. Load about 1 %.*

Five free bands for surgical work or for shaping a whole sound.

| Knob | Range | What it does |
|---|---|---|
| Freq 1 | 30 to 400 | The frequency it works at. |
| Gain 1 | -15 to 15 | Cut or boost of this band, in dB. |
| Q 1 | 0.4 to 10 | How narrow the band is: higher is narrower. |
| Freq 2 | 60 to 1200 | The frequency it works at. |
| Gain 2 | -15 to 15 | Cut or boost of this band, in dB. |
| Q 2 | 0.4 to 10 | How narrow the band is: higher is narrower. |
| Freq 3 | 150 to 4000 | The frequency it works at. |
| Gain 3 | -15 to 15 | Cut or boost of this band, in dB. |
| Q 3 | 0.4 to 10 | How narrow the band is: higher is narrower. |
| Freq 4 | 400 to 8000 | The frequency it works at. |
| Gain 4 | -15 to 15 | Cut or boost of this band, in dB. |
| Q 4 | 0.4 to 10 | How narrow the band is: higher is narrower. |
| Freq 5 | 1000 to 12000 | The frequency it works at. |
| Gain 5 | -15 to 15 | Cut or boost of this band, in dB. |
| Q 5 | 0.4 to 10 | How narrow the band is: higher is narrower. |

Starting points: Mix ready; Bass guitar.

### Stack

*Five amplifier tone stacks. Own design. Load about 0 %.*

The tone controls of five amps without the amp: puts that amp's curve on anything.

| Knob | Range | What it does |
|---|---|---|
| Bass | 0 to 100 | The lows. |
| Middle | 0 to 100 | The mids. |
| Treble | 0 to 100 | The highs. |
| Model | 0 to 4 | Which of the models inside. |
| Level | -15 to 15 | Loudness at the end of this effect. |

Starting points: Tweed, flat-ish; American clean; British rhythm; Modern, scooped.

### Tilt

*Tilt EQ. Own design. Load about 0 %.*

One knob: darker to the left, brighter to the right, around a pivot.

| Knob | Range | What it does |
|---|---|---|
| Tilt | -12 to 12 | Left darker, right brighter. |
| Pivot | 200 to 3000 | The frequency the tilt turns around. |
| Level | -15 to 15 | Loudness at the end of this effect. |

Starting points: Darker; Brighter.

## MOD: modulation

### Barber

*Endless phaser and flanger. Own design. Load about 5 %.*

A phaser that seems to rise or fall forever.

| Knob | Range | What it does |
|---|---|---|
| Rate | 0.01 to 10 | How fast it moves. With Sync on it is a note value. |
| Dir | Rising, Falling | Rising or falling. |
| Mode | Phaser, Filter, Flanger | Which way it works. |
| Depth | 0 to 100 | How far the effect moves. |
| Width | 0 to 100 | How far left and right it spreads. |
| Feedback | -100 to 100 | How much goes round again: more, stronger, longer. |
| Stereo | 0 to 100 | How far the two sides are set apart. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Always rising; Always falling, fast; Rising peaks; Endless flanger.

### Bass Synth

*Synthesizer for bass. Own design. Load about 3 %.*

A bass synthesizer for one note at a time, down to the low B: two oscillators, a third an octave above, and a filter that opens with every note. Mix keeps as much of the real string as you like.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Wave | Saw, Square, Pulse, Sine | The shape of the wave. |
| Pitch | -24 to 24 | By how many half tones. |
| Detune | 0 to 100 | How far the voices are out of tune with each other. |
| Up | 0 to 100 | An oscillator an octave above. |
| Glide | 0 to 100 | How long it takes to slide to the next note. |
| Filter | 40 to 8000 | Which kind of filter, or how far it closes. |
| Reso | 0.5 to 12 | How sharp the filter's peak is. |
| Env | 0 to 100 | How far your playing opens the filter. |
| Decay | 0 to 100 | How long it takes to die away. |
| Track | 50 to 800 | Adapts it to low or high notes. |
| Gate | -80 to -20 | How soon it falls silent between notes. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Saw and string; Square alone; Sub; Acid; Wide.

### Chorus

*Warm compact chorus. Circuit model. Load about 11 %.*

A compact chorus: warm, round, never sickly.

| Knob | Range | What it does |
|---|---|---|
| Rate | 0 to 100 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Mix | 0 to 100 | From dry guitar to effect only. |

Parts: Delay ms, Emph nF, Filter nF, LFO nF, Supply V.

Starting points: Slow and wide; Eighties clean; Quick shimmer.

### Chorus 4

*Three choruses, one vibrato. After a classic design. Load about 3 %.*

Three more choruses: a big one with its preamp and its own filters (also as vibrato), a watery one, and a wide studio tri-chorus.

| Knob | Range | What it does |
|---|---|---|
| Rate | 0.05 to 12 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Model | Big chorus, Big vibrato, Watery, Tri chorus | Which of the models inside. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Delay | 25 to 400 | How late the moved sound comes. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Width | 0 to 100 | How far left and right it spreads. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Big, slow; Big vibrato; Watery, deep; Tri-chorus, wide; Watery, shallow; Watery, later.

### Dark Delay

*Bucket-brigade delay, 300 ms. Circuit model. Load about 7 %.*

A bucket-brigade delay with dark, warm echoes up to 300 ms. It sits with the modulations because of how the pedal's memory is divided.

| Knob | Range | What it does |
|---|---|---|
| Delay | 0 to 100 | How late the moved sound comes. |
| Echo | 0 to 100 | How loud the echoes are. |
| Intensity | 0 to 100 | How strong it is. |

Parts: Filter nF, Emph nF, Bass nF, Max ms, Supply V.

Starting points: Slapback; Dark rhythm echo; Self-made drone.

### Dual Phaser

*Two phasers in one. After a classic design. Load about 6 %.*

Two phasers in one box, in a row for thick chewing or one left and one right.

| Knob | Range | What it does |
|---|---|---|
| Rate A | 0.05 to 18 | How fast it moves. With Sync on it is a note value. |
| Depth A | 0 to 100 | How far the effect moves. |
| Feed A | 0 to 100 | How much goes round again. |
| Rate B | 0.05 to 18 | How fast it moves. With Sync on it is a note value. |
| Depth B | 0 to 100 | How far the effect moves. |
| Feed B | 0 to 100 | How much goes round again. |
| Route | In a row, Left and right | One behind the other, or left and right. |
| Link | Own rate, With A, Against A | How the second generator runs: by itself, with the first, or against it. |
| Shape | Sine, Square | The shape of the movement or of the tail. |
| Center | 0 to 100 | Around which pitch the sweep moves. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Two rates; Linked, singing; Left against right.

### Echo Flange

*Flange, slap, chorus, filter. Own design. Load about 3 %.*

Flanger, slap echo and chorus around one line, in the spirit of the big boxes of the late 1970s. Filter lets the comb stand still, Double plays chorus and slap together.

| Knob | Range | What it does |
|---|---|---|
| Mode | Flange, Hollow, Slap, Chorus, Double, Filter | Which way it works. |
| Rate | 0.05 to 10 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Manual | 0 to 100 | Where the sweep stands. |
| Feedback | -100 to 100 | How much goes round again: more, stronger, longer. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Time | 20 to 150 | How long until the echo comes. With Sync on it is a note value. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Low Cut | 20 to 800 | Takes lows out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Slow jet; Hollow; Slap; Chorus and slap; Standing comb.

### Env Filter

*Funk envelope filter. Circuit model. Load about 5 %.*

The funk envelope filter: opens with your picking. Use a clean, strong signal and set Gain so that soft notes just move it.

| Knob | Range | What it does |
|---|---|---|
| Gain | 0 to 100 | How strongly your playing opens the filter. |
| Peak | 0 to 100 | How sharp the filter's peak is. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Filter | Low-pass, Band-pass, High-pass | Which kind of filter, or how far it closes. |
| Range | Low, Middle, High | How far it reaches. |
| Sweep | Up, Down, By hand | Which way the filter moves. |
| Bias | 0 to 100 | The working point of the circuit: changes feel and character more than level. |

Parts: Decay uF, LDR ohm, LDR ms, Peak k, Supply V.

Starting points: Funk, up; Low-pass bass; Down, liquid.

### Feedback

*Amp feedback at any volume. Own design. Load about 4 %.*

Amp feedback at any volume. Hold a note and it starts to sing, then climbs. Put Hold on a footswitch.

| Knob | Range | What it does |
|---|---|---|
| Partial | Climbs, Note, Octave, Fifth above, Two octaves, Third above | On which partial the feedback sings. |
| Rise | 0 to 100 | How long it takes to come up. |
| Amount | 0 to 100 | How much of the effect. |
| Vibrato | 0 to 100 | How much the pitch wavers. |
| Edge | 0 to 100 | How hard the edges are. |
| Hold | 0 to 1 | On: keeps what is there. Made for a footswitch. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Climbs by itself; Octave, quick; Hold on a switch.

### Flange

*Compact flanger. Circuit model. Load about 10 %.*

The classic flanger: jet sweep with Resonance up, a metallic chorus with it down.

| Knob | Range | What it does |
|---|---|---|
| Manual | 0 to 100 | Where the sweep stands. |
| Depth | 0 to 100 | How far the effect moves. |
| Speed | 0 to 100 | How fast it moves. |
| Resonance | 0 to 100 | How strong the resonance is. |

Parts: Wet k, Res trim k, Emph nF, LFO uF, Clock lo k, Clock hi k, Supply V.

Starting points: Jet, slow; Chorus-like; Metallic, still.

### Flanger

*Four more flangers. After a classic design. Load about 5 %.*

Four more flangers: a liquid one, a very wide one, one with the clear 1980s voice, and through-zero tape flanging.

| Knob | Range | What it does |
|---|---|---|
| Rate | 0.05 to 10 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Feedback | -100 to 100 | How much goes round again: more, stronger, longer. |
| Manual | 0 to 100 | Where the sweep stands. |
| Model | Liquid, Wide, Tape, Eighties | Which of the models inside. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Stereo | 0 to 100 | How far the two sides are set apart. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Liquid, slow; Filter matrix; Wide jet; Tape, through zero; Eighties, slow jet; Eighties lead; Eighties, chorus; Eighties, still metal; Wide, odd; Wide, still.

### Foam Drum

*One turning drum. After a classic design. Load about 3 %.*

One foam drum in front of a guitar speaker, throatier and simpler than a big rotary cabinet.

| Knob | Range | What it does |
|---|---|---|
| Speed | Slow, Fast, Stopped | How fast it moves. |
| Slow | 25 to 300 | The slow speed. |
| Fast | 25 to 200 | The fast speed. |
| Inertia | 10 to 300 | How slowly it changes speed. |
| Doppler | 0 to 200 | The pitch wobble of the turning drum. |
| Throb | 0 to 100 | How much the loudness pulses. |
| Amp | 0 to 100 | Which amp it follows, or how much amp there is behind it. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Distance | 20 to 150 | How far away the microphones stand. |
| Width | 0 to 100 | How far left and right it spreads. |
| Tone | 1 to 100 | Darker to the left, brighter to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Fast; Slow; Driven, deep.

### Free Filter

*Envelope filter, all controls. Circuit model. Load about 4 %.*

The envelope filter with everything on the outside: quacks up or down, four ranges, Attack and Decay of its own. Sweep Off parks the filter where Intensity says. Try it behind a fuzz.

| Knob | Range | What it does |
|---|---|---|
| Sens | 0 to 100 | How little playing it takes to open the filter. Lower for hot pickups. |
| Color | 0 to 100 | How sharp the filter's peak is, up to a whistle. |
| Intensity | 0 to 100 | How far the filter moves; with Sweep Off, where it is parked. |
| Attack | 0 to 100 | How slowly the filter opens. |
| Decay | 0 to 100 | How slowly it closes again. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Mode | Low-pass, Band-pass, High-pass | Which way it works. |
| Range | 0 to 3 | How far it reaches. |
| Sweep | Up, Down, Off | Which way the filter moves. |
| Trigger | Full, Highs | What the filter listens to: everything, or only the highs of your picking. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Parts: LDR k, LDR ms, Hold uF, Supply V.

Starting points: Auto-wah; Down, pure; Bass guitar; Parked filter.

### Glitch

*Stutters and repeats. Own design. Load about 1 %.*

Stutters, reversals and tape stops in time with the music, by chance or while you hold it.

| Knob | Range | What it does |
|---|---|---|
| Mode | Stutter, Backwards, Half speed, Tape stop, Mixture | Which way it works. |
| Rate | 1.5 to 20 | How fast it moves. With Sync on it is a note value. |
| Chance | 0 to 100 | How often something happens. |
| Slice | 2, 3, 4, 6, 8, 16 | Into how many pieces a step is cut. |
| Pitch | -12 to 12 | By how many half tones. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Soft | 0 to 100 | Softens the edges. |
| Hold | 0 to 1 | On: keeps what is there. Made for a footswitch. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Eighths, now and then; Mixture; Falling ratchet; Backwards.

### Grains

*Clouds of short pieces. Own design. Load about 2 %.*

Your last second and a half, cut into short pieces and strewn back: a shimmer around the notes, a dark cloud, a stutter. Put Hold on a footswitch: the moment stands still and you play over it.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Size | 20 to 500 | How long each piece is. |
| Density | 1 to 50 | How many pieces a second; with Sync, a note value. |
| Time | 0 to 1000 | How far back the pieces come from. |
| Spray | 0 to 100 | How widely the places are strewn. |
| Pitch | As played, Octave up, Octave down, Both octaves, Fifths, All up, All down | By how many half tones. |
| Reverse | 0 to 100 | How many grains play backwards. |
| Hold | 0 to 1 | The moment stands still while you play over it. For a footswitch. |
| Feedback | 0 to 100 | How much goes round again: more, stronger, longer. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Width | 0 to 100 | How far left and right it spreads. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Shimmer; Dark cloud; Stutter; Backwards; Fifths.

### Harm. Trem

*Three amp tremolos and more. After a classic design. Load about 1 %.*

Three kinds of amplifier tremolo: the harmonic one, where lows and highs take turns, the soft swell of a moving bias, and the choppy optical one. Also square and panning.

| Knob | Range | What it does |
|---|---|---|
| Rate | 0.1 to 10 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Mode | Harmonic, Bias, Optical, Square, Pan | Which way it works. |
| Shape | 0 to 100 | The shape of the movement or of the tail. |
| Crossover | 100 to 3000 | The frequency where lows and highs part. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Spread | 0 to 100 | How far left and right it spreads. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Brown amp, medium; Slow and deep; Bias, gentle; Optical, choppy; Stutter; Panning.

### Hold Pad

*Holds a chord like a pad. After a classic design. Load about 4 %.*

Holds a chord like a pad while you play over it. Put Hold on a footswitch, or let Auto catch every new chord.

| Knob | Range | What it does |
|---|---|---|
| Hold | 0 to 1 | On: keeps what is there. Made for a footswitch. |
| Auto | Off, Fades, Holds | On: it decides for itself, from your playing. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Frozen | 0 to 100 | How loud the held sound is. |
| Attack | 5 to 5000 | How quickly it reacts to a new note. |
| Release | 5 to 10000 | How quickly it lets go. |
| Move | 0 to 100 | Lets the held notes drift against each other. |
| Tone | 500 to 16000 | Darker to the left, brighter to the right. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| Sens | -70 to -10 | How easily your playing sets it off. |
| Wait | 0 to 250 | Pressed right after a pick, how long to wait until its noise is over. |

Starting points: Pad behind your playing; Footswitch freeze; Slow pad, no dry; Organ.

### LoFi

*Old sampler, worn record. Own design. Load about 2 %.*

Old sampler, bent record, small speaker: from slightly worn to unrecognizable.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Rate | 1000 to 44100 | How fast it moves. With Sync on it is a note value. |
| Bits | 2 to 16 | The word length of the sampler: fewer is rougher. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Image | 0 to 100 | Lets the sampler's mirrored highs through. |
| Warble | 0 to 100 | The pitch wobble of a bent record. |
| Noise | 0 to 100 | Background noise of an old machine. |
| Crackle | 0 to 100 | Dust and scratches. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Old sampler; Worn record; Toy; Telephone.

### Micro

*Micro pitch, studio wide. Own design. Load about 2 %.*

A few cents down on the left and up on the right: the wide 1980s solo sound without chorus wobble.

| Knob | Range | What it does |
|---|---|---|
| Cents L | -50 to 50 | How far out of tune, in hundredths of a half tone. |
| Cents R | -50 to 50 | How far out of tune, in hundredths of a half tone. |
| Delay L | 0 to 150 | How late the moved sound comes. |
| Delay R | 0 to 150 | How late the moved sound comes. |
| Feedback | 0 to 100 | How much goes round again: more, stronger, longer. |
| Width | 0 to 100 | How far left and right it spreads. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Wet | 0 to 100 | How loud the moved sound is. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Studio wide; Strong; Climbing echoes; Stereo doubler.

### Octave Synth

*Four voices, moving filter. Own design. Load about 3 %.*

A synthesizer made of the note itself: guitar, octave up, square wave and octave down into a filter that travels at every note, with a bowed attack. The bass version is inside. One note at a time, first in the chain.

| Knob | Range | What it does |
|---|---|---|
| Preamp | 0 to 100 | How strong your guitar goes in: more tracks and holds longer. |
| Guitar | 0 to 100 | Volume of your own guitar. |
| Octave | 0 to 100 | Volume of the voice an octave above. |
| Square | 0 to 100 | Volume of the fuzz voice, which holds steady until the note ends. |
| Sub | 0 to 100 | Volume of the voice an octave below. |
| Attack | 0 to 100 | Fades every note in, like a bow. |
| Reso | 0 to 100 | How sharply the filter sings. |
| Start | 0 to 100 | Where the filter jumps at every note. |
| Stop | 0 to 100 | Where the filter goes from there. |
| Sweep | 0 to 100 | How fast it goes. |
| Trigger | 0 to 100 | How readily it notices a new note. |
| Version | Guitar, Bass | Which build of the pedal: changes all its parts at once. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Upwards; Downwards, square; Bowed; Organ of octaves; Bass guitar.

### Phase

*One-knob four-stage phaser. Circuit model. Load about 9 %.*

One knob of late-1970s swirl. Regen goes from softer to stronger feedback.

| Knob | Range | What it does |
|---|---|---|
| Speed | 0 to 100 | How fast it moves. |
| Depth | 0 to 100 | How far the effect moves. |
| Bias | 0 to 100 | The working point of the circuit: changes feel and character more than level. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Regen | Soft, Medium, Strong | How much goes round again: stronger swirl. |
| Vibe | Off, On | Staggers the stages as in a lamp-driven phaser. |

Parts: Stages nF, Regen k, Fet R k, LFO uF, Supply V.

Starting points: Slow swirl; Softer, quick lead swirl; Strong growl; Fast, rotary-like.

### Phaser

*Four more phasers. After a classic design. Load about 4 %.*

Four more phasers: a thick one, a six-stage one, a lush ten-stage one, and a free one with 2 to 12 stages.

| Knob | Range | What it does |
|---|---|---|
| Rate | 0.05 to 10 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Feedback | -100 to 100 | How much goes round again: more, stronger, longer. |
| Model | Thick, Six-stage, Free, Ten-stage | Which of the models inside. |
| Stages | 2 to 12 | How many stages: more notches, thicker swirl. |
| Center | 0 to 100 | Around which pitch the sweep moves. |
| Caps | 25 to 400 | Moves the whole sweep up or down. |
| Shape | 0 to 100 | The shape of the movement or of the tail. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Stereo | 0 to 100 | How far the two sides are set apart. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Thick, slow; Color switch; Six-stage; Twelve stages, deep; Ten-stage, 1; Ten-stage, 2; Ten-stage, 3; Ten-stage, 4.

### Ring

*Ring mod, frequency shifter. After a classic design. Load about 1 %.*

Bell-like, clangy sums and differences, or a frequency shifter: a few Hz give an endless, slow phaser. Also a vintage-style ring modulator that falls silent between notes, and a driven one, plain or filtered.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Freq | 0 to 4000 | The frequency it works at. |
| Fine | 0 to 10 | Small steps of pitch. |
| Mode | Ring, Ring and note, Shift up, Shift down, Up and down, Vintage 1, Vintage 2, V. 2 filter | Which way it works. |
| Rate | 0.1 to 10 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Feedback | 0 to 100 | How much goes round again: more, stronger, longer. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Drive | 0 to 100 | Volume into the two old ring modulators: more overdrives them. |
| Squelch | 0 to 100 | Vintage 1 only: how loud a note must be before the ring opens. 0 leaves it open. |

Starting points: Robot voice; Bell; Barber pole; Detuned wide; Vintage 1, scale tones; Vintage 2, filtered.

### Rotary

*Rotary speaker and its amp. After a classic design. Load about 4 %.*

A rotary speaker with its own tube amplifier and crossover; horn and drum speed up and slow down at their own pace. Put Speed on a footswitch.

| Knob | Range | What it does |
|---|---|---|
| Speed | Slow, Fast, Stop | How fast it moves. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Horn/Drum | 0 to 100 | Balance of the treble horn and the bass drum. |
| Slow | 25 to 300 | The slow speed. |
| Fast | 25 to 200 | The fast speed. |
| Inertia | 10 to 300 | How slowly it changes speed. |
| Distance | 10 to 150 | How far away the microphones stand. |
| Width | 0 to 100 | How far left and right it spreads. |
| Depth | 0 to 150 | How far the effect moves. |
| Horn Tone | 0 to 100 | How bright the horn is. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Slow, always on; Fast; Growl, fast; Half mixed.

### Slicer

*Rhythmic gate. Own design. Load about 0 %.*

Cuts held chords into a rhythm of sixteen steps. With Sync it follows the tempo.

| Knob | Range | What it does |
|---|---|---|
| Rate | 0.5 to 30 | How fast it moves. With Sync on it is a note value. |
| Pattern | 1 to 16 | Which rhythm or shape it plays. |
| Depth | 0 to 100 | How far the effect moves. |
| Length | 5 to 100 | How long the slices or the springs are. |
| Edge | 0 to 100 | How hard the edges are. |
| Pan | 0 to 100 | How far it goes from side to side. |
| Swing | 0 to 100 | Delays the off-beats. |
| Dull | 0 to 100 | Leaves a muffled sound in the gaps. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Eighth notes; Sixteenth pattern; Side to side; Soft pulse.

### Soft Phase

*Subtle two-stage phaser. After a classic design. Load about 2 %.*

The subtle two-stage phaser: watery, without throb.

| Knob | Range | What it does |
|---|---|---|
| Speed | 0.05 to 10 | How fast it moves. |
| Depth | 0 to 100 | How far the effect moves. |
| Caps | 25 to 400 | Moves the whole sweep up or down. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Stereo | 0 to 100 | How far the two sides are set apart. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Always on, slow; Watery; Vibrato.

### Steps

*Arpeggio in the key. Own design. Load about 3 %.*

Turns a held note into an arpeggio in the key, in time.

| Knob | Range | What it does |
|---|---|---|
| Key | 0 to 11 | The key of the song, or what the effect listens to. |
| Scale | 0 to 7 | The scale the notes are taken from. |
| Rate | 0.5 to 20 | How fast it moves. With Sync on it is a note value. |
| Pattern | Up, Down, Up and down, Octaves, Fifths, Scale, Jumping, Random | Which rhythm or shape it plays. |
| Gate | 5 to 100 | How soon it falls silent between notes. |
| Glide | 0 to 100 | How long it takes to slide to the next note. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Steps | 0 to 100 | How many steps. |
| Spread | 0 to 100 | How far left and right it spreads. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Up in C major; Octaves; At random in A minor.

### Strings

*String machine for chords. Own design. Load about 19 %.*

The string machine of the seventies, played by your guitar, chords and all. Four choirs, slow to come and slow to go; Ensemble makes them shimmer, wide in stereo.

| Knob | Range | What it does |
|---|---|---|
| Cello | 0 to 100 | The choir an octave below. |
| Viola | 0 to 100 | The choir at the guitar's own pitch. |
| Violin | 0 to 100 | The choir an octave above. |
| High | 0 to 100 | The choir two octaves above. |
| Attack | 0 to 100 | How quickly it reacts to a new note. |
| Release | 0 to 100 | How quickly it lets go. |
| Sustain | 0 to 100 | How long notes hold: more gain, more compression. |
| Ensemble | 0 to 100 | Three lines swaying against each other: what makes the sound of these machines. |
| Bright | 0 to 100 | Lifts the very top. |
| Width | 0 to 100 | How far left and right it spreads. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Behind the guitar; Strings alone; Low pad; Quick, organ-like.

### Synth

*Guitar synthesizer. Own design. Load about 3 %.*

A two-oscillator synthesizer that follows single notes, with a filter that opens on every pick stroke.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Wave | Saw, Square, Pulse, Sine | The shape of the wave. |
| Pitch | -24 to 24 | By how many half tones. |
| Detune | 0 to 100 | How far the voices are out of tune with each other. |
| Sub | 0 to 100 | More bass, or a voice an octave below. |
| Glide | 0 to 100 | How long it takes to slide to the next note. |
| Filter | 80 to 8000 | Which kind of filter, or how far it closes. |
| Reso | 0.5 to 12 | How sharp the filter's peak is. |
| Env | 0 to 100 | How far your playing opens the filter. |
| Decay | 0 to 100 | How long it takes to die away. |
| Track | 100 to 1500 | Adapts it to low or high notes. |
| Gate | -80 to -20 | How soon it falls silent between notes. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Saw lead; Synth bass; Sine, gliding; Hollow square under the guitar.

### Tape

*Two tape machines. Own design. Load about 3 %.*

Two tape machines: warm saturation, doubling, slapback, and real tape flanging when they run almost together.

| Knob | Range | What it does |
|---|---|---|
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Speed | Slow, Middle, Fast | How fast it moves. |
| Bump | 0 to 100 | The bass bump of a tape head. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Wobble | 0 to 100 | How much the pitch wobbles. |
| Deck 2 | 0 to 100 | The second machine: how loud it is. |
| Lag | -10 to 500 | How late the second machine is. |
| Drift | 0 to 100 | How freely the second machine wanders. |
| Width | 0 to 100 | How far left and right it spreads. |
| Hiss | 0 to 100 | Tape hiss. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Always on; Pushed, slow tape; Doubled, wide; Tape flanging; Slapback.

### Thicken

*Two to four short delays, wide. Own design. Load about 2 %.*

Up to four copies of your guitar, 2 to 50 ms late, each with its own time, level and place: one player becomes several, without hearing an echo. Put an echo behind it. The whole stays as loud as before, and in mono it turns hollow far less than plain copies do.

| Knob | Range | What it does |
|---|---|---|
| Time 1 | 2 to 50 | How late copy 1 comes. Up to about 15 ms it only adds body and width; above 30 ms a double begins to be heard. |
| Level 1 | 0 to 100 | How loud copy 1 is; 0 turns it off. |
| Place 1 | -100 to 100 | Where copy 1 stands: -100 left, 0 middle, 100 right. |
| Time 2 | 2 to 50 | How late copy 2 comes. Up to about 15 ms it only adds body and width; above 30 ms a double begins to be heard. |
| Level 2 | 0 to 100 | How loud copy 2 is; 0 turns it off. |
| Place 2 | -100 to 100 | Where copy 2 stands: -100 left, 0 middle, 100 right. |
| Time 3 | 2 to 50 | How late copy 3 comes. Up to about 15 ms it only adds body and width; above 30 ms a double begins to be heard. |
| Level 3 | 0 to 100 | How loud copy 3 is; 0 turns it off. |
| Place 3 | -100 to 100 | Where copy 3 stands: -100 left, 0 middle, 100 right. |
| Time 4 | 2 to 50 | How late copy 4 comes. Up to about 15 ms it only adds body and width; above 30 ms a double begins to be heard. |
| Level 4 | 0 to 100 | How loud copy 4 is; 0 turns it off. |
| Place 4 | -100 to 100 | Where copy 4 stands: -100 left, 0 middle, 100 right. |
| Drift | 0 to 100 | Every copy wanders a little by itself, like players who are never quite together. |
| Low Cut | 20 to 800 | Keeps the lows out of the copies, so they stay firm. |
| Smooth | 0 to 100 | Blurs the copies, so the sound does not turn hollow or metallic. |

Starting points: Two amplifiers; Several amplifiers; Fat in the middle; Wall; Bass, lows kept.

### Touch

*Phaser moved by the picking. Own design. Load about 4 %.*

A phaser moved by your picking instead of a clock: hard notes go further.

| Knob | Range | What it does |
|---|---|---|
| Sens | 0 to 100 | How easily your playing sets it off. |
| Range | -100 to 100 | How far it reaches. |
| Attack | 1 to 500 | How quickly it reacts to a new note. |
| Release | 10 to 3000 | How quickly it lets go. |
| Center | 0 to 100 | Around which pitch the sweep moves. |
| Stages | 2 to 8 | How many stages: more notches, thicker swirl. |
| Feedback | -100 to 100 | How much goes round again: more, stronger, longer. |
| Depth | 0 to 100 | How far the effect moves. |
| Rate | 0.05 to 10 | How fast it moves. With Sync on it is a note value. |
| Stereo | 0 to 100 | How far the two sides are set apart. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Touch; Downwards; Slow bloom.

### Trem

*Optical tremolo with shape. Circuit model. Load about 3 %.*

An optical tremolo with control over the shape: from soft pulse to hard chop, evenly spaced or limping.

| Knob | Range | What it does |
|---|---|---|
| Rate | 0 to 100 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Symmetry | 0 to 100 | How long up against how long down. |
| Spacing | 0 to 100 | From even to limping. |
| Smooth | 0 to 100 | Softens steps and edges. |

Parts: LFO uF, LDR ohm, LDR ms, Supply V.

Starting points: Amp tremolo; Deep throb; Choppy.

### Twin Chorus

*Chorus with two slow waves. Own design. Load about 3 %.*

A chorus moved by two slow waves at once, so it never quite repeats, or two choruses side by side. Low Cut keeps the lows dry and steady: the setting for bass.

| Knob | Range | What it does |
|---|---|---|
| Rate | 0.05 to 10 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Rate 2 | 0.05 to 10 | Speed of the second wave. |
| Depth 2 | 0 to 100 | How far the second wave moves the pitch. |
| Mode | One line, Two lines | Which way it works. |
| Mix | 0 to 100 | From dry guitar to effect only. |
| Delay | 2 to 30 | How late the moved sound comes. |
| Low Cut | 20 to 800 | Takes lows out of the effect. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Width | 0 to 100 | How far left and right it spreads. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Slow and deep; Wide; Bass; Slow and fast.

### Twin Filter

*Two filters, every note. Circuit model. Load about 6 %.*

Two sharp filters that open together with every note, like a mouth: made for bass, odd and vocal on guitar. Fuzz sends a hard-clipped copy through the filters. Low and High set how far each one opens; Blend brings the clean sound back.

| Knob | Range | What it does |
|---|---|---|
| Sens | 0 to 100 | How little playing it takes to open the filters. |
| Fuzz | 0 to 1 | Sends the clipped signal of the detector through the filters instead of the clean one. |
| Low | 0 to 100 | How far the lower filter opens. A trimmer inside the original. |
| High | 0 to 100 | How far the upper filter opens. A trimmer inside the original. |
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Parts: Low nF, High nF, Peak k, Decay uF, In nF, Supply V.

Starting points: Talking bass; With clean lows; Fuzz mouth; Barely moving.

### Vibe

*Lamp-driven throb. Circuit model. Load about 14 %.*

The throbbing lamp-driven swirl of the late 1960s. Chorus mixes the dry sound in, Vibrato is only the moving one.

| Knob | Range | What it does |
|---|---|---|
| Speed | 0 to 100 | How fast it moves. |
| Intensity | 0 to 100 | How strong it is. |
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Mode | Chorus, Vibrato | Which way it works. |
| Offset | 0 to 100 | Trims the lamp's working point. |

Parts: Stage 1 nF, Stage 2 nF, Stage 3 pF, Stage 4 nF, Lamp ms, LDR min k.

Starting points: Slow and deep; Fast; Vibrato.

### Vibrato

*Real pitch vibrato. Circuit model. Load about 11 %.*

Real pitch wobble, all of the sound through the delay line, no dry signal. Rise lets it grow after you switch it on; Mix at 50 makes a chorus of it.

| Knob | Range | What it does |
|---|---|---|
| Rate | 0 to 100 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 100 | How far the effect moves. |
| Rise | 0 to 100 | How long it takes to come up. |
| Mix | 0 to 100 | From dry guitar to effect only. |

Parts: Delay ms, Emph nF, Filter nF, LFO nF, Supply V.

Starting points: Gentle, always on; Deep and slow; Seasick; Fades in on held notes; Half dry, chorus.

### Voices

*Two voices in the key. Own design. Load about 4 %.*

One or two harmony voices that stay in the key you set. For single notes, behind or before the distortion.

| Knob | Range | What it does |
|---|---|---|
| Key | 0 to 11 | The key of the song, or what the effect listens to. |
| Scale | 0 to 7 | The scale the notes are taken from. |
| Voice 1 | -14 to 14 | Which step of the scale this voice sings: 2 is a third up, 4 a fifth, 7 an octave. |
| Voice 2 | -14 to 14 | Half tones between the chord and a second voice. |
| Level 1 | 0 to 100 | Loudness at the end of this effect. |
| Level 2 | 0 to 100 | The second voice; at zero it is off and costs nothing. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Detune | 0 to 50 | How far the voices are out of tune with each other. |
| Glide | 0 to 100 | How long it takes to slide to the next note. |
| Spread | 0 to 100 | How far left and right it spreads. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Thirds in C major; Third and fifth in A minor; Third above in E minor; Sixth below and octave.

### Widener

*Width without audible movement. After a classic design. Load about 3 %.*

Widens the sound without audible movement. Four buttons, press and forget; best in stereo.

| Knob | Range | What it does |
|---|---|---|
| Mode | 1 to 4 | Which way it works. |
| Mix | 0 to 200 | From dry guitar to effect only. |
| Rate | 25 to 400 | How fast it moves. With Sync on it is a note value. |
| Depth | 0 to 150 | How far the effect moves. |
| Stereo | Output A alone, Both outputs | How far the two sides are set apart. |
| Delay ms | 2.5 to 12 | How late the moved sound comes, in milliseconds. |
| Level | 0 to 100 | Loudness at the end of this effect. |

Starting points: Subtle, always on; Wide clean; Thick.

## DLY: delays

### 12-Bit

*Three early digital delays. After a classic design. Load about 6 %.*

Three early digital delays: a compact one, a rack whose input stage thickens the guitar as well, and an eight-bit one with grainy, bright repeats.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Time | 20 to 4000 | How long until the echo comes. With Sync on it is a note value. |
| Repeats | 0 to 100 | How many echoes. Near the top they may feed themselves. |
| Model | Compact, Rack, Eight-bit | Which of the models inside. |
| Band | 25 to 150 | How wide the sound of the repeats is. |
| Grit | 0 to 100 | How rough the converter is. |
| Mod Rate | 0.1 to 10 | How fast the repeats sway. |
| Mod Depth | 0 to 100 | How far the repeats sway. |
| Invert | 0 to 1 | Turns every other repeat over. |
| Hold | 0 to 1 | On: keeps what is there. Made for a footswitch. |
| Width | 0 to 100 | How far left and right it spreads. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |
| Preamp | 1 to 100 | Rack only: how hard its input stage is driven. 50 is as loud as it came in; above that it thickens and clips. |
| Low Cut | Flat, 125 Hz, 250 Hz, 500 Hz | Rack only: thins the echoes from below. |

Starting points: Compact pedal, quarter notes; Rack, wide and swaying; Rack, always on; Eight-bit; Flanger from a delay; Compact, runaway.

### Chip Echo

*Two small, cheap echoes. After a classic design. Load about 3 %.*

Two small echoes made with one cheap chip. Soft stays out of the way; Worn sends its repeats through two diodes, so they get warmer and darker each time. Turning Delay bends the pitch.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Delay | 30 to 1000 | How late the moved sound comes. |
| Feedback | 0 to 100 | How much goes round again: more, stronger, longer. |
| Version | Soft, Worn | Which build of the pedal: changes all its parts at once. |
| Filter C | 40 to 250 | How dark the repeats are. |
| Grain | 0 to 100 | The chip's own hiss and grit. It follows your playing and grows with the delay time. |
| Depth | 0 to 100 | How far the effect moves. |
| Rate | 0.1 to 10 | How fast it moves. With Sync on it is a note value. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Soft, always on; Slapback; Worn ambience; Long, grainy trails.

### Climb

*Delay whose repeats climb. After a classic design. Load about 3 %.*

Every repeat moves by an interval: crystal echoes that climb, or sink into the dark. The Doubler setting is the thick, slightly nervous doubling of the late 1970s.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Time | 20 to 4000 | How long until the echo comes. With Sync on it is a note value. |
| Repeats | 0 to 100 | How many echoes. Near the top they may feed themselves. |
| Pitch L | -24 to 24 | By how many half tones. |
| Pitch R | -24 to 24 | By how many half tones. |
| Detune | 0 to 50 | How far the voices are out of tune with each other. |
| Grain | 10 to 500 | The length of the grains, or how coarse it is. |
| Smooth | Glitches, Best splice, Doubler | Softens steps and edges. |
| Stay | 0 to 1 | Keeps every repeat at the first interval. |
| Reverse | 0 to 1 | How many grains play backwards. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Climbing octaves; Crystals; Fifth and octave; Wide detune; Doubler, thickener; Doubler, climbing.

### Cloud

*Echoes that melt together. Own design. Load about 6 %.*

Repeats that melt into a cloud. Octave makes it rise, Hold freezes it.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Time | 20 to 4000 | How long until the echo comes. With Sync on it is a note value. |
| Repeats | 0 to 100 | How many echoes. Near the top they may feed themselves. |
| Smear | 0 to 100 | How much the repeats blur. |
| Octave | 0 to 100 | The octave: on, or how strong. |
| Swell | 0 to 100 | How slowly it opens. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Mod | 0 to 100 | A slow movement of the sound. |
| Hold | 0 to 1 | On: keeps what is there. Made for a footswitch. |
| Width | 0 to 100 | How far left and right it spreads. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Soft cloud; Octave cloud; Swell pad; Long smear.

### Delay

*Clean digital delay. Own design. Load about 2 %.*

The clean one: exact repeats in stereo, ping-pong, two times at once, or reversed. Duck keeps the echoes out of the way while you play.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Time | 20 to 4000 | How long until the echo comes. With Sync on it is a note value. |
| Repeats | 0 to 100 | How many echoes. Near the top they may feed themselves. |
| Mode | Stereo, Ping-pong, Dual, Reverse | Which way it works. |
| Ratio | 10 to 200 | In Dual mode: the second time, in per cent of the first. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Mod Rate | 0.1 to 10 | How fast the repeats sway. |
| Mod Depth | 0 to 100 | How far the repeats sway. |
| Duck | 0 to 100 | Turns the effect down while you play and up in the gaps. |
| Width | 0 to 100 | How far left and right it spreads. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Quarter notes; Slapback; Dotted eighths; Ping-pong; Out of the way when playing.

### Drum

*Magnetic drum, four heads. After a classic design. Load about 9 %.*

Four heads around a magnetic drum make the echoes fall in rhythms. Swell turns them into something like a reverb.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Time | 60 to 1000 | How long until the echo comes. With Sync on it is a note value. |
| Repeats | 0 to 100 | How many echoes. Near the top they may feed themselves. |
| Heads | 1, 2, 3, 4, 1+2, 2+4, 3+4, 1+3, 2+3, 1+2+3, 2+3+4, All four | Which playback heads you hear. |
| Mode | Echo, Repeat, Swell | Which way it works. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Wow | 0 to 100 | The slow wobble of a tape or record. |
| Wear | 0 to 100 | How worn the heads are. |
| Spread | 0 to 100 | How far left and right it spreads. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Four heads; Dotted eighth, one head; Swell; Worn and wide.

### Dub

*Filter echo for dub. Own design. Load about 2 %.*

A filter inside the echo's loop: every repeat gets darker, thinner or more vocal. Made for dub.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Time | 20 to 4000 | How long until the echo comes. With Sync on it is a note value. |
| Repeats | 0 to 100 | How many echoes. Near the top they may feed themselves. |
| Type | Low-pass, Band-pass, High-pass | Which kind. |
| Freq | 60 to 8000 | The frequency it works at. |
| Res | 0 to 100 | How sharp the filter's peak is. |
| Depth | 0 to 100 | How far the effect moves. |
| Rate | 0.1 to 10 | How fast it moves. With Sync on it is a note value. |
| Shape | Sine, Ramp, Random steps | The shape of the movement or of the tail. |
| Env | -100 to 100 | How far your playing opens the filter. |
| Width | 0 to 100 | How far left and right it spreads. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Slow sweep; Dub; Random steps.

### Dusk Echo

*Dark analog-style delay. After a classic design. Load about 3 %.*

A dark analog-style delay: warm echoes that sit behind the guitar and never argue with it. Mod adds a slow chorus to the echoes only. Regen holds by itself from about 70.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Delay | 20 to 1200 | How late the moved sound comes. |
| Regen | 0 to 100 | How much goes round again: stronger swirl. |
| Mod | 0 to 1 | A slow sway of the echoes. Depth and Rate are trimmers inside the original. |
| Depth | 0 to 100 | How far the effect moves. |
| Rate | 0.1 to 10 | How fast it moves. With Sync on it is a note value. |
| Filter C | 40 to 250 | How dark the repeats are. |
| Compander | 0 to 1 | How much the noise reduction around the delay breathes. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Always on, behind; Slapback, dark; Mod, floating; Long lead.

### OilCan

*Spinning disc echo. After a classic design. Load about 9 %.*

Echoes on a spinning oil-covered disc: murky, wobbling, never quite gone. Up to 330 ms as the originals, longer if you like.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Time | 10 to 1000 | How long until the echo comes. With Sync on it is a note value. |
| Repeats | 0 to 100 | How many echoes. Near the top they may feed themselves. |
| Heads | One, Two, Three close, Short and long | Which playback heads you hear. |
| Wobble | 0 to 100 | How much the pitch wobbles. |
| Murk | 0 to 100 | How dark and muddy the repeats are. |
| Residue | 0 to 100 | How much old sound stays on the disc. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Spread | 0 to 100 | How far left and right it spreads. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Shaky echo; Warble; Murky reverb.

### Sound on Sound

*Sound on sound, 23 s. Own design. Load about 1 %.*

Play a line, it comes back up to 23 seconds later, and layers pile up into a slow orchestra. Switch Send off to solo over it.

| Knob | Range | What it does |
|---|---|---|
| Time s | 0.2 to 23 | Length of the loop, in seconds. |
| Sustain | 0 to 100 | How much of the old layers stays each time round. |
| Send | 0 to 1 | On: what you play goes into the loop. |
| Age | 0 to 100 | How worn the machine is: every round loses a little more. |
| Wow | 0 to 100 | The slow wobble of a tape or record. |
| Way | Forward, Backwards | Forward or backwards. |
| Width | 0 to 100 | How far left and right it spreads. |
| Echo | 0 to 100 | How loud the echoes are. |
| Dry | 0 to 100 | How loud the untouched guitar is. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |

Starting points: Six-second loop; Slow orchestra; Backwards.

### Tape Echo

*Tape echo with a sliding head. After a classic design. Load about 5 %.*

Tape echo with a sliding head: warm repeats that lose highs and lows, and a preamp that flatters the dry sound.

| Knob | Range | What it does |
|---|---|---|
| Echo | 0 to 100 | How loud the echoes are. |
| Time | 60 to 1200 | How long until the echo comes. With Sync on it is a note value. |
| Sustain | 0 to 100 | How much goes round again: more repeats. Near 80 they feed themselves. |
| Rec Lvl | 0 to 100 | How hot the tape is recorded. |
| Preamp | 0 to 100 | Drives the preamp in front. |
| Tape Tone | 2000 to 12000 | How bright the tape is. |
| Wow | 0 to 100 | The slow wobble of a tape or record. |
| Flutter | 0 to 100 | The fast wobble of a tape. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Slapback; Always-on preamp and echo; Long, hot tape; Worn machine.

### Taps

*Pattern delay, 8 echoes. Own design. Load about 4 %.*

Up to eight echoes in a rhythm: dotted eighths, gallops, triplets, a clave, speeding up or slowing down.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Time | 60 to 2000 | How long until the echo comes. With Sync on it is a note value. |
| Repeats | 0 to 100 | How many echoes. Near the top they may feed themselves. |
| Pattern | Eighths, Dotted eighths, Dotted + quarter, Gallop, Triplets, Shuffle, Clave, Slowing down, Speeding up, Sixteenths, Cluster, Broken | Which rhythm or shape it plays. |
| Taps | 1 to 8 | How many of the echoes you hear. |
| Shape | 0 to 100 | The shape of the movement or of the tail. |
| Spread | 0 to 100 | How far left and right it spreads. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Mod | 0 to 100 | A slow movement of the sound. |
| Duck | 0 to 100 | Turns the effect down while you play and up in the gaps. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Dotted eighth and quarter; Gallop; Growing; Cluster as a room.

### Three Heads

*Tape echo with three heads. Circuit model. Load about 5 %.*

The space-age tape echo: three heads, spring-like warmth, and self-oscillation when Intensity is high. Turn Time while it repeats and it bends.

| Knob | Range | What it does |
|---|---|---|
| Echo | 0 to 100 | How loud the echoes are. |
| Time | 20 to 4000 | How long until the echo comes. With Sync on it is a note value. |
| Intensity | 0 to 100 | How strong it is. |
| Heads | 1 to 7 | Which playback heads you hear. |
| Input | 0 to 100 | How hard the amp's input is hit. |
| Bass | 0 to 100 | The lows. |
| Treble | 0 to 100 | The highs. |
| Wow | 0 to 100 | The slow wobble of a tape or record. |
| Flutter | 0 to 100 | The fast wobble of a tape. |
| Age | 0 to 100 | How worn the machine is: every round loses a little more. |
| C56 Bass | 25 to 400 | A part of the bass control: larger reaches further down. |
| C61 Treb | 25 to 400 | A part of the treble control: larger reaches further down. |
| Width | 0 to 100 | How far left and right it spreads. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Slapback; Three heads, gallop; Dub; Worn tape.

### Warm Echo

*Analog echo with chorus. After a classic design. Load about 4 %.*

Warm analog echo with chorus or vibrato on the repeats: the sound of many a dreamy delay part.

| Knob | Range | What it does |
|---|---|---|
| Blend | 0 to 100 | How much of the clean guitar is mixed in. |
| Time | 20 to 1200 | How long until the echo comes. With Sync on it is a note value. |
| Feedback | 0 to 100 | How much goes round again: more, stronger, longer. |
| Input | 0 to 100 | How hard the amp's input is hit. |
| Depth | 0 to 100 | How far the effect moves. |
| Rate | 0.1 to 10 | How fast it moves. With Sync on it is a note value. |
| Model | Classic, Dark modern | Which of the models inside. |
| Filter C | 50 to 200 | How dark the repeats are. |
| Compander | 0 to 1 | How much the noise reduction around the delay breathes. |
| Level | 0 to 100 | Loudness at the end of this effect. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Warm echo; Chorus echo; Driven input; Edge of runaway.

## RVB: reverbs

### Burst

*Gated, reverse and bloom. Own design. Load about 10 %.*

Reverbs that are no rooms: gated, reversed, or blooming.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Mode | Gated, Reverse, Bloom | Which way it works. |
| Time | 60 to 1200 | How long until the echo comes. With Sync on it is a note value. |
| Shape | 0 to 100 | The shape of the movement or of the tail. |
| Repeat | 0 to 100 | How much goes round again. |
| Predelay | 0 to 200 | The pause before the reverb starts. Keeps the guitar clear. |
| Density | 0 to 100 | From single echoes to a smooth tail. |
| Mod | 0 to 100 | A slow movement of the sound. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Gated drums; Reverse; Bloom; Bright and short.

### D-First

*Dense early digital reverb. After a classic design. Load about 6 %.*

A dense, slightly dark early digital reverb with its own movement.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Decay | 400 to 20000 | How long it takes to die away. |
| Predelay | 0 to 250 | The pause before the reverb starts. Keeps the guitar clear. |
| Low | 25 to 300 | The lows. |
| High | 10 to 100 | The highs. |
| Mod | 0 to 100 | A slow movement of the sound. |
| Conv | 0 to 1 | The old converter: its grain on quiet sounds. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 10000 | Takes highs out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: First digital plate; Vocal; Long.

### D-Hall

*Early digital hall and plate. After a classic design. Load about 5 %.*

The studio hall of countless records of the 1980s: concert hall, chamber and plate, wide and slightly grainy.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Program | Concert hall, Chamber, Plate | Which kind of room. |
| Decay | 600 to 70000 | How long it takes to die away. |
| Bass | 25 to 300 | The lows. |
| Crossover | 100 to 2000 | The frequency where lows and highs part. |
| Treble | 10 to 100 | The highs. |
| Predelay | 0 to 250 | The pause before the reverb starts. Keeps the guitar clear. |
| Depth | 0 to 100 | How far the effect moves. |
| Diffusion | 0 to 100 | How quickly echoes blur into a tail. |
| Mod | 0 to 100 | A slow movement of the sound. |
| Conv | 0 to 1 | The old converter: its grain on quiet sounds. |
| High Cut | 1000 to 10000 | Takes highs out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Concert hall; Chamber; Plate; Endless hall.

### Hall

*Rooms and halls. Own design. Load about 6 %.*

Rooms from small to church, with first reflections and tail set apart.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Type | Room, Chamber, Hall, Church, Cloud | Which kind. |
| Decay | 200 to 20000 | How long it takes to die away. |
| Predelay | 0 to 170 | The pause before the reverb starts. Keeps the guitar clear. |
| Size | 50 to 150 | How large the room is. |
| Treble | 10 to 100 | The highs. |
| Bass | 25 to 200 | The lows. |
| Diffusion | 0 to 100 | How quickly echoes blur into a tail. |
| Early | 0 to 100 | How loud the first reflections are. |
| Mod | 0 to 100 | A slow movement of the sound. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Small room; Hall, medium; Church; Cloud.

### Plate

*Plate reverb. After a classic design. Load about 6 %.*

Dense and bright from the first moment: the studio reverb for a guitar that should stay in front.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Decay | 500 to 8000 | How long it takes to die away. |
| Predelay | 0 to 170 | The pause before the reverb starts. Keeps the guitar clear. |
| Treble | 10 to 100 | The highs. |
| Bass | 25 to 200 | The lows. |
| Disperse | 0 to 150 | How much later the lows of each echo arrive. |
| Size | 50 to 150 | How large the room is. |
| Mod | 0 to 100 | A slow movement of the sound. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Vocal plate; Always on, small; Long and dark; Bright.

### Pulse

*Reverb with tremolo. Own design. Load about 6 %.*

Reverb with a tremolo on it: a pulsing room behind a still guitar, or both together.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Decay | 500 to 20000 | How long it takes to die away. |
| Predelay | 0 to 170 | The pause before the reverb starts. Keeps the guitar clear. |
| Size | 50 to 150 | How large the room is. |
| Treble | 10 to 100 | The highs. |
| Bass | 25 to 200 | The lows. |
| Speed | 0.1 to 12 | How fast it moves. |
| Depth | 0 to 100 | How far the effect moves. |
| Wave | Sine, Square, Harmonic | The shape of the wave. |
| All | Reverb only, Everything | What the tremolo moves: only the reverb, or everything. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Sync | 0 to 1 | On: the time or rate is a note value and follows the patch's tempo. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Pulsing room; Everything, harmonic; Square.

### Shimmer

*Octave-up reverb. Own design. Load about 7 %.*

A long hall whose tail climbs in octaves. Slow chords turn into an organ-like glow.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Decay | 500 to 20000 | How long it takes to die away. |
| Shimmer | 0 to 100 | How much of the shifted sound goes round. |
| Pitch | -12 to 24 | By how many half tones. |
| Predelay | 0 to 170 | The pause before the reverb starts. Keeps the guitar clear. |
| Size | 50 to 150 | How large the room is. |
| Treble | 10 to 100 | The highs. |
| Bass | 25 to 200 | The lows. |
| Swell | 0 to 100 | How slowly it opens. |
| Mod | 0 to 100 | A slow movement of the sound. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Octave glow; Strong; Fifth; Swell pad.

### Spring

*Spring reverb. Circuit model. Load about 9 %.*

The splash and drip of a spring tank, as in a combo or the separate box that surf bands used.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Dwell | 0 to 100 | How hard the spring is hit. |
| Tone | 0 to 100 | Darker to the left, brighter to the right. |
| Unit | Separate box, Combo | Which unit. |
| Tank | Two long, Three long, Three small, Two tiny | Which spring tank. |
| Decay | 300 to 8000 | How long it takes to die away. |
| Damp | 0 to 100 | How fast the highs die. |
| Length | 50 to 150 | How long the slices or the springs are. |
| Corner | 50 to 125 | Where the spring stops passing highs. |
| Chirp | 0 to 150 | The "drip" of a spring. |
| Smear | 0 to 100 | How much the repeats blur. |
| Wobble | 0 to 100 | How much the pitch wobbles. |
| Width | 0 to 100 | How far left and right it spreads. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Combo; Surf box; Dark and long; Just a little.

### Still

*Reverb that can stand still. Own design. Load about 6 %.*

A cloud you can stop in time: Hold keeps it for good while you play over it.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Decay | 500 to 20000 | How long it takes to die away. |
| Hold | 0 to 1 | On: keeps what is there. Made for a footswitch. |
| Layer | 0 to 100 | How much new playing is let into the held sound. |
| Rise | 0 to 100 | How long it takes to come up. |
| Motion | 0 to 100 | Moves the sound slowly between left and right. |
| Size | 50 to 150 | How large the room is. |
| Treble | 10 to 100 | The highs. |
| Bass | 25 to 200 | The lows. |
| Mod | 0 to 100 | A slow movement of the sound. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Cloud, Hold on a switch; Slow pad; Held, new notes added.

### Worn

*Lo-fi, wobbling reverb. Own design. Load about 8 %.*

A reverb played back from a worn tape and a dusty record, while the guitar stays clean.

| Knob | Range | What it does |
|---|---|---|
| Mix | 0 to 100 | From dry guitar to effect only. |
| Decay | 500 to 20000 | How long it takes to die away. |
| Predelay | 0 to 170 | The pause before the reverb starts. Keeps the guitar clear. |
| Size | 50 to 150 | How large the room is. |
| Treble | 10 to 100 | The highs. |
| Wow | 0 to 100 | The slow wobble of a tape or record. |
| Flutter | 0 to 100 | The fast wobble of a tape. |
| Grain | 0 to 100 | The length of the grains, or how coarse it is. |
| Drive | 0 to 100 | How hard it is driven: more distortion and sustain. |
| Dust | 0 to 100 | Scratches of an old record. |
| Low Cut | 20 to 1000 | Takes lows out of the effect. |
| High Cut | 1000 to 16000 | Takes highs out of the effect. |
| Width | 0 to 100 | How far left and right it spreads. |
| Trail | 0 to 1 | On: echoes and reverb ring out when the block is switched off. |

Starting points: Old tape room; Seasick; Old sampler; Dusty record.

## VOL: volume

### Volume

*Volume pedal. Own design. Load about 1 %.*

The volume pedal. Set a minimum to switch between rhythm and lead level with your foot; Treble keeps the highs when it is turned down.

| Knob | Range | What it does |
|---|---|---|
| Volume | 0 to 100 | Loudness at the end of this effect. |
| Taper | 0 to 100 | From straight to audio-like. |
| Minimum | 0 to 100 | What is left with the heel down. |
| Treble | 0 to 100 | The highs. |

Starting points: Volume pedal; Rhythm to lead switch; Rolled back, still bright.

## Factory patches

The blocks that are on, from PRE to VOL.

| Place | Name | Blocks |
|---|---|---|
| 01-A | 60s 100 watt | Chime combo > Gate > 4x12 half > Hall > Volume |
| 01-B | 80s British | Dusk edge > Gate > 4x12 half > Hall > Volume |
| 01-C | Big black | Triple clean > 4x12 half > Spring > Volume |
| 01-D | Big chime | Lunchbox raw > Gate > 4x10 open > Hall > Volume |
| 02-A | Big clean | Warm clean > 4x10 open > Hall > Volume |
| 02-B | Big tweed | Bass head > 4x12 half > Spring > Volume |
| 02-C | Boutique A | Dusk clean > Blaze 2x12 > Hall > Volume |
| 02-D | Dense gain | Night high > Gate > Tale 4x12 > Volume |
| 03-A | Diode lead | Lunchbox raw > Gate > 4x12 half > Hall > Volume |
| 03-B | First British | Bass head > 4x12 half > Hall > Volume |
| 03-C | Fluid drive | Fluid lead > Gate > 4x12 half > Hall > Volume |
| 03-D | Focused crunch | Lunchbox fat > Gate > Tale 4x12 > Volume |
| 04-A | Hot crunch | Lunchbox raw > Gate > 4x12 half > Hall > Volume |
| 04-B | Liquid crunch | Modern gain > Gate > 4x12 half > Hall > Volume |
| 04-C | Lunchbox fat | Lunchbox fat > Gate > DIY 2x10 > Hall > Volume |
| 04-D | Metal lead | Dusk lead > Gate > Tale 4x12 > Volume |
| 05-A | Modern Brit | Classic high > Gate > 4x12 half > Hall > Volume |
| 05-B | Polished lead | Polished lead > Gate > Tale 4x12 > Volume |
| 05-C | Rack rock | Rack rock > Gate > 4x12 half > Hall > Volume |
| 05-D | Small black | Warm clean > 4x12 half > Spring > Volume |
| 06-A | Small chime | Chime combo > 4x10 open > Hall > Volume |
| 06-B | Small tweed | Small American > 4x12 half > Spring > Volume |
| 06-C | Touch, full | Dusk drive > Gate > Blaze 2x12 > Hall > Volume |
| 06-D | Transistor cln | Solid clean > Harp 2x10 > Widener > Plate > Volume |
| 07-A | Vocal overdrive | Warm lead > Gate > 4x10 open > Plate > Volume |
| 07-B | Amp Drive | Amp Drive > Modern drive > 4x12 half > Hall > Volume |
| 07-C | Bias Fuzz | Bias Fuzz > Smooth lead > Gate > 4x12 half > Hall > Volume |
| 07-D | Big Brit pedal | Big Brit > Triple clean > 4x12 half > Hall > Volume |
| 08-A | Blend Drive | Blend Drive > Polished cln > 4x12 half > Hall > Volume |
| 08-B | Brit Box | Brit Box > Triple clean > Gate > 4x12 half > Hall > Volume |
| 08-C | Chime pedal | Chime > Triple clean > Gate > 4x12 half > Hall > Volume |
| 08-D | Clear Drive | Clear Drive > Warm clean > 4x12 half > Hall > Volume |
| 09-A | Contour | Contour > Triple clean > Gate > 4x12 half > Hall > Volume |
| 09-B | Filter Dist | Filter Dist > Triple clean > Gate > 4x12 half > Hall > Volume |
| 09-C | Full Drive | Full Drive > Polished cln > 4x12 half > Hall > Volume |
| 09-D | Glassy Drive | Glassy Drive > Polished cln > 4x12 half > Hall > Volume |
| 10-A | Hard Dist | Hard Dist > 70s master more > Gate > 4x12 half > Hall > Volume |
| 10-B | Heavy Dist | Heavy Dist > 70s master more > Gate > 4x12 half > Hall > Volume |
| 10-C | Logic Drive | Logic Drive > Polished cln > 4x12 half > Hall > Volume |
| 10-D | Mid Drive | Mid Drive > Polished cln > 4x12 half > Hall > Volume |
| 11-A | Mid Sweep | Mid Sweep > Triple clean > Gate > 4x12 half > Hall > Volume |
| 11-B | Modern Brit box | Modern Brit > Edge clean > Gate > 4x12 half > Hall > Volume |
| 11-C | Round Fuzz Ge | Round Fuzz > Smooth lead > Gate > 4x12 half > Hall > Volume |
| 11-D | Sustainer 70s | Sustainer > Smooth lead > Gate > 4x12 half > Hall > Volume |
| 12-A | Sustainer exp. | Sustainer > Smooth lead > Gate > 4x12 half > Hall > Volume |
| 12-B | Switch Oct | Switch Oct > Warm lead > Gate > 4x12 half > Hall > Volume |
| 12-C | Three-stage fuzz | Round Fuzz > Lunchbox fat > Gate > 4x12 half > Hall > Volume |
| 12-D | Touch Amp late | Touch Amp > Polished cln > 4x12 half > Hall > Volume |
| 13-A | Trafo Octave | Trafo Octave > Smooth lead > Gate > 4x12 half > Hall > Volume |
| 13-B | Tube Stage lead | Tube Stage > Warm clean > Gate > 4x10 open > Hall > Volume |
| 13-C | Vocal Drive | Vocal Drive > Polished cln > 4x12 half > Hall > Volume |
| 13-D | Wide Fuzz | Wide Fuzz > Smooth lead > Gate > 4x12 half > Hall > Volume |
| 14-A | Early digital | Solid clean > Harp 2x10 > 12-Bit > Hall > Volume |
| 14-B | First digital | Polished cln > 4x12 half > D-First > Volume |
| 14-C | Gallop echoes | Solid clean > Harp 2x10 > Taps > Hall > Volume |
| 14-D | Magnetic drum | Warm clean > 4x10 open > Drum > Hall > Volume |
| 15-A | Oil can | Polished cln > 4x12 half > OilCan > Spring > Volume |
| 15-B | Old tape room | Warm clean > 4x12 half > Worn > Volume |
| 15-C | Two tapes | Warm clean > 4x12 half > Tape > Spring > Volume |
| 15-D | 60s crunch | Smooth lead > 4x12 half > Hall > Volume |
| 16-A | 80s rock | Mid Drive > Lunchbox raw > Gate > 4x12 half > Plate > Volume |
| 16-B | Always-on pair | Blend Drive > Warm clean > 4x12 half > Three Heads > Spring > Volume |
| 16-C | Chainsaw | Heavy Dist > Dusk clean > Gate > 4x12 half > Volume |
| 16-D | Class A chime | Triple clean > 4x10 open > Spring > Volume |
| 17-A | Country snap | Squash > Triple clean > Gate > 4x12 half > Tape Echo > Spring > Volume |
| 17-B | Doom | Doom Sustain > Dusk clean > Gate > DIY 2x10 > Volume |
| 17-C | Dub filter | Polished cln > 4x12 half > Dub > Spring > Volume |
| 17-D | Eighties clean | Sustain > Solid clean > Harp 2x10 > Widener > Delay > Plate > Volume |
| 18-A | Focused lead | Lunchbox fat > Gate > Tale 4x12 > Delay > Hall > Volume |
| 18-B | Grunge | Hard Dist > Triple clean > Gate > 4x12 half > Chorus 4 > Hall > Volume |
| 18-C | Hot and tight | Tight Gain > Chime combo > Gate > Tale 4x12 > Volume |
| 18-D | Liquid lead | Stage lead > Gate > Tale 4x12 > Warm Echo > Plate > Volume |
| 19-A | Lunchbox crunch | Lunchbox raw > DIY 2x10 > Hall > Volume |
| 19-B | Open and rich | Touch Amp > Modern clean > Blaze 2x12 > Plate > Volume |
| 19-C | Quiet metal | Dusk lead > Hiss Filter > Tale 4x12 > Volume |
| 19-D | Small combo | Opto > Polished cln > 4x12 half > Spring > Volume |
| 20-A | Surf | Warm clean > 4x12 half > Trem > Spring > Volume |
| 20-B | Touch crunch | Triple warm > Blaze 2x12 > Hall > Volume |
| 20-C | Tweed crunch | Small American > 4x12 half > Hall > Volume |
| 20-D | US metal | Mid Drive > Dusk lead > Gate > Tale 4x12 > Volume |
| 21-A | Brassy riff | First Fuzz > Polished cln > 4x12 half > Spring > Volume |
| 21-B | Dotted echoes | FET Comp > Triple clean > 4x10 open > Delay > Hall > Volume |
| 21-C | Elastic clean | Tape Pre > Modern clean > 4x12 half > Warm Echo > Plate > Volume |
| 21-D | Fluid lead | Fluid lead > Gate > 4x12 half > Delay > Hall > Volume |
| 22-A | Hot-rod lead | Tape Pre > Chime combo > Gate > 4x12 half > Phase > Tape Echo > Plate > Volume |
| 22-B | Memphis lead | Tube Stage > Dusk crunch > Gate > 4x10 open > Thicken > 12-Bit > Plate > Volume |
| 22-C | Slow and deep | Round Fuzz > Smooth lead > 4x12 half > Vibe > Plate > Volume |
| 22-D | Southern blues | Mid Drive > Bass head > 4x12 half > Spring > Volume |
| 23-A | Space lead | Sustainer > Dusk clean > 4x10 open > Flanger > Delay > Hall > Volume |
| 23-B | Stacked choir | Treble Up > Triple clean > 4x10 open > Hall > Volume |
| 23-C | Vocal lead | Vocal Drive > Chime combo > 4x10 open > Warm Echo > Plate > Volume |
| 23-D | Wall of guitars | Wall Fuzz > Big clean > Gate > 4x12 half > Volume |
| 24-A | Always rising | Polished cln > 4x12 half > Barber > Hall > Volume |
| 24-B | Bright strings | Sparkle > Solid clean > Harp 2x10 > Plate > Volume |
| 24-C | Foam Drum | Warm clean > 4x12 half > Foam Drum > Spring > Volume |
| 24-D | Quack | Pickup > Triple clean > 4x12 half > Spring > Volume |
| 25-A | Touch phaser | Warm clean > 4x12 half > Touch > Hall > Volume |
| 25-B | Tube limiter | Tube Limit > Triple clean > 4x12 half > Plate > Volume |
| 25-C | Two phasers | Polished cln > 4x12 half > Dual Phaser > Hall > Volume |
| 25-D | Wide solo | Warm lead > Gate > 4x10 open > Micro > Plate > Volume |
| 26-A | Arpeggio in C | Solid clean > Harp 2x10 > Steps > Hall > Volume |
| 26-B | Crystals | Solid clean > Harp 2x10 > Climb > D-Hall > Volume |
| 26-C | Drawbar organ | Organ > Polished cln > 4x12 half > Rotary > Hall > Volume |
| 26-D | Endless cloud | Solid clean > Harp 2x10 > Still > Volume |
| 27-A | Pulsing room | Warm clean > 4x12 half > Pulse > Volume |
| 27-B | Singing feedback | Chime combo > Gate > 4x12 half > Feedback > Hall > Volume |
| 27-C | Sitar in D | Sitar > Polished cln > 4x12 half > Hall > Volume |
| 27-D | Slow bloom | Swell > Polished cln > 4x12 half > Cloud > Shimmer > Volume |
| 28-A | Slow orchestra | Solid clean > Harp 2x10 > Sound on Sound > Hall > Volume |
| 28-B | Talking guitar | Vowel > Smooth lead > Gate > 4x12 half > Hall > Volume |
| 28-C | Thirds in C | Warm lead > Gate > 4x10 open > Voices > Hall > Volume |
| 28-D | Twelve strings | 12-String > Solid clean > Harp 2x10 > Hall > Volume |
| 29-A | Two below solo | Two Below > Smooth lead > Gate > 4x12 half > Hall > Volume |
| 29-B | Bass Combo | Bass Combo > Bass head > Gate > Bayou 2x12 > Volume |
| 29-C | Bass Fuzz | Bass Fuzz > Wide crunch > Bayou 2x12 > Volume |
| 29-D | Bass Grind | Bass Grind > Bass head > Bayou 2x12 > Volume |
| 30-A | Chorus bass | Bass Comp > Bass head > Bayou 2x12 > Twin Chorus > Volume |
| 30-B | Direct bass | Bass Comp > Bass Direct > Volume |
| 30-C | Double grind | Double Grind > Polished cln > Bayou 2x12 > Volume |
| 30-D | Funk bass | Bass Comp > Bass Filter > Rack clean > Bayou 2x12 > Volume |
| 31-A | Modern bass | Polished cln > Box 4x6 > Volume |
| 31-B | Old studio bass | Bass Pre > Rack clean > Stack 8x10 > Volume |
| 31-C | Rock bass | Bass Comp > Bass Split > Rack clean > Bayou 2x12 > Volume |
| 31-D | Singing bass | Bass Comp > Six Bass > Polished cln > Stack 8x10 > Hall > Volume |
| 32-A | Slap bass | Bass Comp > Polished cln > Box 4x6 > Bass EQ > Volume |
| 32-B | Synth bass | Bass Comp > Polished cln > Bayou 2x12 > Bass Synth > Volume |
| 32-C | Three-band bass | 3-Band > Rack clean > Bayou 2x12 > Volume |
| 32-D | Tube bass | Rack clean > Bayou 2x12 > Volume |
