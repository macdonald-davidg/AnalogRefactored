# Changelog

AnalogRefactored for the GP-200. Newest first. Numbers: big step . new things . corrections. The list of effects ([EFFECTS](docs/EFFECTS.md)) lists every effect.

## 1.1.3 (2026-12-29, pre-release)

- **Fixed:** a block set to None has no light: its own key stays dark, and so does a footswitch with only None behind it. In the builds since 1.0.1 the firmware did not know its None again, because it has another name inside in this edition. This also counts for the expression pedal: with None in the wah block it stays on the volume.

## 1.1.2 (2026-12-28, pre-release)

- **Fixed:** the light of a footswitch that turns blocks on and off shows what the blocks do, however they were switched: its own press, the block's key, the PARA menu, the editor, MIDI or a scene. Color of the first one that is on; yellow with all of them off; dark if only None is behind it.
- **PLL Harmony** holds the note: a pitch finder of our own takes the place of the original's trigger, which jumped at overtones, second strings and noise. New knob Track: 0 steady (from the start, also in patches you have saved), 1 as the original.
- **Editor:** None is the first choice in every category of the catalog, and Take out empties the block of the effect you hear.

## 1.1.1 (2026-12-28, pre-release)

Corrections and wishes after the first round of testing 1.1.0.

- **Fixed:** effects that need more than the whole processor no longer lock the pedal. Within a fraction of a second it switches one off, the one chosen last if it is heavy, else the heaviest, and says which. The warning before that now comes at 90 %.
- **Fixed:** BACK and SAVE open the hardware check on every screen, also when they are not pressed at exactly the same moment.
- **Fixed:** the amplifier voice Small American made a high tone of its own. It was trained again and is silent without a guitar.
- **Changed:** Polished clean is clean at low Gain, Warm lead starts with much less drive, and the capture Rack solo A comes from a recording with more gain.
- **Changed:** Gain of the effect Captures starts at 34 instead of 50 when you choose it, and goes down to almost nothing. Most captures were made with a weaker signal than a guitar gives here. Patches you have saved keep their setting.
- **New:** the looper's page shows how many seconds are left of how many, in red for the last ten.
- **New order:** the effects of a block stand in alphabetical order, on the pedal and in the editor. The factory patches stand in groups (basic amps, drives, echoes and reverbs, styles, players and bands, modulation, special effects, bass), alphabetical in each.
- **Changed:** the factory patch Doom has a new chain that sustains instead of cutting out.
- **Editor:** a click in the catalog plays the effect at once; Undo takes it back.
- **Setup, Input** shows the load each kind of guitar puts on the pickup.

## 1.1.0 (2026-12-28, pre-release)

- **New for bass:** Bass Pre, Bass Comp, Bass Split (clean lows, driven highs), Bass Filter, Bass EQ, Bass Synth, Six Bass (preamp and fuzz of the late 1960s), Double Grind (two distortions side by side), and nine bass patches at the end of the factory patches.
- **New: Thicken**, a delay only for thickening: up to four copies, 2 to 50 ms late, each with its own time, level and place.
- **New:** Chord Shift (another tuning, capo, chord bends), Strings (a string machine that plays chords), Grains, Twin Chorus, Echo Flange, Pick Shape, Acoustic Pre, Band Gate, One Gate, Cuts.
- **Squash** has Tone, Release and Dry, **Swell** can follow the tempo. Patches made before keep their sound.
- **Changed circuits:** Big Brit, Chime, Bass Combo, Small Brit, Bass Direct2, One Trans., Simple Fuzz, Range Wah, Film Wah, Two Below, Octave Synth and parts of Brit Fuzz, One Boost, Vocal Wah, Flanger, Passive EQ, Hiss Filter, Ring and Drum. They now stand on sources whose makers allow it, or on designs of our own. **Patches with them sound a little different, and some of their knobs have changed:** look at them once.
- **Gone:** Smooth Pre. A patch that has it, or any effect this firmware does not know, plays without that block instead of falling silent or losing its cabinet.
- **Hints:** now for every effect, also in the editor and the plugin; our own designs are marked.
- **Changed:** ten factory patches made room for new ones. Factory places you have never saved have the new patches at once; for the others choose Setup, Reset, Factory patches, which replaces everything in 01-A to 32-D.
- **New:** forty-one amplifier voices in seven effects: Clean, Combo, Brit, Lead, Triple, Modern and Club Amps. Learned from captures and recordings whose makers allow it; [NOTICES](NOTICES.md) names them. With Gain at 50 each plays as it was captured. In Modern gain the Gain knob is the amplifier's own.
- **Changed:** the factory patches of 01-A to 32-D play with the voice that comes nearest to the one they were made with, now out of fifty-one instead of ten. Patches you have saved stay as they are.
- **Changed:** a block's list of effects may be longer than 100.

## 1.0.2 (2026-12-28, pre-release)

Corrections; effects, voices, captures and cabinets as in 1.0.1.

- **Fixed:** in 25 factory patches the middle knob under the display turned nothing; it is the amplifier's Volume again. Factory patches that were never saved have it at once. Where they were saved or reset before, choose Setup, Reset, Factory patches on the pedal; that replaces everything in 01-A to 32-D.
- **Changed:** in the AMP block the pedal's screens name the voice or the capture that plays, beside it the effect.
- **Changed:** over USB the running firmware gives AnalogRefactored as its maker instead of the pedal's. Number and product name stay, so that drivers keep working.
- **Editor, fixed:** its list of patches kept the old names after the pedal had put its factory patches back.
- **Boot loader 1.1:** the maker's own update program stood still at the end of the first part. It fills up the last block, and 1.0 refused that.

## 1.0.1 (2026-12-27, pre-release)

The first public edition: the program and the effects of 1.0.0, built from this repository alone.

- **Changed:** ten amplifier voices in one effect, Studio Amps, and 13 captures, all of the author's own equipment; 70 cabinets whose authors let them be passed on. Voices, captures and cabinets made from recordings of others are not in it; the factory patches play with substitutes.
- **Changed:** long effect names are no longer cut in the files.

## 1.0.0 (2026-12-27)

The first full release: the same program and sounds as 0.9.4.

- **Changed:** new name, AnalogRefactored (before: GP-200 Redux), on the start picture, the update screen, the editor and the plugin.
- **Changed:** neutral names for all effects, amplifier voices, captures, cabinets, versions and factory patches; patches keep working, because they store numbers, not names.
- **Changed:** boot loader 1.0, the same program as 0.5 with the new name and number.
- **Fixed:** wrong descriptions of some knobs in the editor and the plugin (the cabinet's Blend, the amplifiers' Depth, the gains of the parametric equalizers and others).
- **Plugin 1.0.0:** the new names; sounds as in 0.9.2.
- **New:** user manual, changelog, effects log, notices and license.

## 0.9.4 (2026-12-27)

- **Fixed:** Bias Fuzz could overload the processor at extreme settings. Highest load measured on the pedal with such settings: 111 % before, 68 % now (56 % while playing).
- **Changed:** the page "Too much for the processor" shows the highest measured load of each effect instead of a usual one.
- **Editor, new:** recovery over USB when nothing in the pedal starts; one button puts in the AnalogRefactored boot loader.
- **Boot loader 0.5:** holding BACK in the update screen takes two seconds as described (about four before).

## 0.9.3 (2026-12-27)

- **New:** input meter at the left edge; the output meter moved to the right edge.
- **Fixed:** a boot loader can be written again after the power failed in the middle.

## 0.9.2 (2026-12-27)

- **New:** the AnalogRefactored boot loader can be put in, and the former one back, always with a question at the pedal.
- **Boot loader 0.4:** first one used on a pedal. Checks the firmware by its sum, counts failed starts and then offers recovery, holds two copies of its updater, sends only changed parts, leaves with BACK.
- **Fixed:** watchdog, and the reason shown for the last start.

## 0.9.1 (2026-12-27)

- **New:** the firmware carries a check sum; the memory chip protects the boot loader's place; hardware check (BACK and SAVE).
- **Editor, new:** page Firmware: installs, goes back, recovers.
- **Fixed:** Twin Filter became distorted when played hard.

## 0.9.0 (2026-12-26)

The first version with a number of its own. Everything before was a numbered trial.

- **New:** name and start picture, four more color schemes (seven in all).
- Contains all that was built from 2026-12-21 on, see below.

## Before 0.9.0: trial builds (2026-12-21 to 2026-12-26)

| Date | What came in |
|---|---|
| 12-21 | first own effects: equalizers, sustaining fuzz, filter distortion, mid drive, blend drive and others, calculated from circuits; the general circuit solver; 51 circuit pedals |
| 12-22 | gate, spring reverb, tape echo; reverbs, delays, modulation, compressors, pitch, wah, volume, cabinets; first amplifier voices |
| 12-23 | own screens; own looper, drums, tuner and MIDI; captures; factory patches. The first build with our screens on the pedal |
| 12-24 | own handling of sound, patches, settings and editor messages; own drivers for all parts of the pedal; own start: from here no program code of the original firmware is used. New editor |
| 12-25 | NAM A2 files; scenes; plugin; lower processor load in several steps; vintage fuzzes, open-back cabinet; more speakers |
| 12-26 | effects worked out anew from their circuits (chorus, vibrato, compressors, limiters, console and passive equalizers and others); last additions: PLL harmony, envelope filters, octave synthesizer, feedback distortion, amp tremolos. The list of effects is closed. New, lighter solver: the heaviest effects take about half |

## Editor

| Date | What |
|---|---|
| 12-24 | new editor: play, patches, catalog, setup |
| 12-25 | captures and impulse responses by dropping files; scenes; processor load per effect |
| 12-26 | page Firmware |
| 12-27 | boot loader; recovery over USB |

## Plugin (Blank Board)

| Version | Date | What |
|---|---|---|
| 1.0.0 | 12-27 | new names and knob descriptions |
| 0.9.2 | 12-27 | Twin Filter and Bias Fuzz as in firmware 0.9.4 |
| 0.9.1 | 12-26 | the lighter solver |
| 0.9.0 | 12-26 | the closed list of effects; reset in the CLAP format works |
| 0.5.0 to 0.8.0 | 12-25 to 12-26 | new effects as in the trial builds |
| 0.4.0 | 12-25 | vintage fuzzes and corrections |
| 0.3.0 | 12-25 | lower load; shows its delay |
| 0.2.0 | 12-25 | chains side by side |
| 0.1.0 | 12-25 | first version, VST3 and CLAP |

## Known limits

- Tested on one pedal. Mac, Linux and further recording programs are untested.
- Hold Pad does not repeat itself bit for bit between plugin and reference; the difference is rounding.
- After a new effect is loaded, its first moment can take more processor than its usual figure.
