# AnalogRefactored for the GP-200: user manual

Version 1.1.3. AnalogRefactored is independent, community-made firmware for the GP-200 multi-effects pedal, with an editor for your computer and a plugin for your recording software.

**AnalogRefactored is not made, approved, supported or endorsed by the maker of the pedal, or by any other company or person.** Please read [Before you start](#before-you-start) first. The full notices are in [NOTICES](../NOTICES.md).

## What AnalogRefactored is

AnalogRefactored replaces the whole program inside the pedal: what starts it, what you see, how it is played, and every effect.

| | In numbers |
|---|---|
| Effects | 219 in ten blocks, many with several versions |
| Amplifiers | 51 voices in 8 effects, and a player for captures |
| Captures | 13 built in, 10 places for your own |
| Cabinets | 70 built in, 20 places for your own impulse responses |
| Patches | 256 places, 128 factory patches, up to four scenes in each |
| Drums | 100 styles, 33 sounds |
| Looper | up to 180 seconds, up to seven undo steps |

### What it changes

| Subject | With AnalogRefactored |
|---|---|
| Effects | All are written for this project. For most drives and many modulation effects the behavior of an analog circuit is calculated part by part, so their inner parts (capacitors, diodes, supply voltage) can be knobs too |
| Scenes | Four states of one patch, changed at once and without a gap |
| Captures | Plays amplifier captures in the open NAM format (A2 files) as they are |
| Screens | New from the ground up: values as words, processor load before you load an effect, stage view, input and output meters, seven color schemes |
| Tuner | 12 tunings, a strobe picture, from low B to high notes, and it works while you play through the effects |
| Looper | Several undo and redo steps, half speed, backwards, in time with the drums |
| Order of effects | Free: every block can stand anywhere |
| Editor | One page that opens in a browser, without installation: play, patches, catalog, settings, firmware |
| Safety | The firmware carries its own check sum; the start-up program checks it, protects itself and offers a recovery screen |

### What stays the same

The pedal's hardware, its jacks, its 256 patch places and its MIDI controller numbers. Patches made with the pedal's original firmware use effects that AnalogRefactored does not have: such patches play without those blocks. Save your old patches before you change.

## Before you start

**Use AnalogRefactored at your own risk.** It comes without any warranty.

1. Changing the firmware may end the warranty of your pedal. Ask its seller or maker if that matters to you.
2. **Make a backup** of your patches first, with the program you use now.
3. Use the pedal's own power supply. Do not switch the pedal off and do not pull the USB cable while something is being written.
4. AnalogRefactored was developed and tested on one pedal. Other units and hardware revisions are untested.
5. **Keep the volume low** when you try new sounds. Fuzz, feedback and self-oscillating effects can become loud suddenly. Protect your hearing and your speakers.
6. Keep a copy of the original firmware from the maker's own website, so that you can go back.

## Installing

You need a computer with Chrome or Edge, a USB cable, the firmware file (`.bin`) and the page `AnalogRefactored editor.html`. Close any other program that talks to the pedal.

### The first time

1. Plug the pedal into the computer and switch it off.
2. Hold the **two middle footswitches and PARA** and switch it on. Let go when the update screen shows.
3. Open the editor page, press **Install or recover firmware**, choose the file.
4. The page tells what the file is and checks it. Press **Install**. It takes about two minutes the first time.
5. The pedal restarts by itself and shows the name and the version.

### Later updates

Connect the running pedal in the editor, open **Firmware**, choose the file, press **Install**. The page offers to save all 256 patches first. With the AnalogRefactored boot loader an update takes about half a minute, because only what has changed is sent.

### The AnalogRefactored boot loader (optional)

The boot loader is the small program that starts the pedal and holds the update screen. The AnalogRefactored one checks the firmware before starting it, installs faster and can bring itself back.

1. Editor, **Firmware**, **Boot loader**: press **Save a copy** and keep the file. It belongs to your very pedal.
2. Press **Put in ours**. The pedal asks on its own screen.
3. **Hold SAVE** on the pedal. Writing takes about five seconds. **Do not switch off.** The pedal restarts.

A message from the computer alone can never write it: somebody has to hold SAVE at the pedal.

### Going back

Install any older version of AnalogRefactored, or the maker's original firmware file, in the same way. The copy of your first boot loader goes back with **Put in another**.

## The pedal at a glance

| Control | What it does |
|---|---|
| Large knob, **PARA** | turns through patches, pages and lists; press: edit, choose, confirm |
| Knobs 1 to 3 | the three values shown above them |
| Block buttons (PRE to VOL) | open a block for editing; hold: switch it on or off |
| **BACK** | one step back; on the home screen: overview or stage view |
| **SAVE** | save the patch; hold: save at once in the same place |
| **DRUM** | start and stop the drums; hold: drum page |
| **GLOBAL** | Setup |
| Footswitches 1 to 8 | as set for the patch or for all patches |
| Volume | the output level |

### The home screen

The **overview** shows the patch, its blocks in their order, the values of knobs 1 to 3 and what the footswitches do. The **stage view** shows the patch in large letters. BACK changes between them, and the pedal remembers which you use.

- **Left edge:** input meter, your guitar behind the Input level setting. OVER: the input itself was at its end. Turn the guitar or its signal down.
- **Right edge:** output meter. 0 dB is where the outputs clip with the volume knob all the way up.
- **CPU:** how busy the processor is with this patch.

## Patches

Turn PARA on the home screen to choose a patch. Patches stand in banks of four, 01-A to 64-D. The factory patches fill 01-A to 32-D, in groups, alphabetical in each.

**Save:** press SAVE, choose a place with PARA, give it a name if you like, press SAVE again. Holding SAVE stores at once in the present place.

### Editing a block

1. Press the button of the block, or PARA on the home screen.
2. Knobs 1 to 3 change the three values. Turn PARA for the next page, and on to the next block.
3. Press PARA for another effect. The list shows how much processor each one takes **before** you load it. Knob 1 filters the list (for DST: Overdrive, Distortion, Fuzz, Bass).
4. Press the block's button again to switch it on or off.

A part value at 0 reads **As built**: the effect uses the value of its version. Turn it only if you want to experiment.

### The patch's own pages

In Edit, turn PARA to the left past the first block.

| Page | What it sets |
|---|---|
| Level | volume, pan and tempo of the patch |
| Scene | which scene is on show, and whether a turned knob changes this scene or all |
| Knob 1 to Knob 3 | what the three knobs do on the home screen |
| Loop, Send | where the FX loop starts and ends, parallel, series or off; send and return level |
| Switch | which blocks each Ctrl switch turns on and off |
| Pedal, Range | what the expression pedals move (up to three controls each), and from where to where |

### The order of the blocks

Hold PARA on the home screen. Turn to a block, press to pick it up, turn to carry it, press to put it down. BACK while carrying undoes it. Each block can stand anywhere in the chain. Setup, Moving decides if the sound goes on meanwhile.

### When the processor has too much to do

Each effect takes part of the processor. The CPU figure should stay below about 85 %. Above 90 % the pedal shows a page with the heaviest effects and the highest load it has measured for each. Switch one off or choose a lighter one. If the effects need more than there is, the pedal switches one off by itself, so that the sound goes on: the one you chose last if it is heavy, else the heaviest. The page tells which.

Heavier: captures from A2 files (about 35 %), amp voices (about 17 %), some fuzzes, whole-chord octaves. Lighter: equalizers, gates, most delays.

## Scenes

A scene is one of up to four states of the same patch: which blocks are on, if the FX loop is on, and up to 24 knob values of its own. Changing scenes loads nothing, so it is immediate and echoes ring on.

1. Edit, turn PARA left to the patch's pages, **Scene**. Knob 1 chooses scene 2. It starts as a copy.
2. Change what should be different: switch a drive on, raise the volume. A small number at a knob tells that this value belongs to the scene.
3. Give a footswitch the function Scene 1 to 4, or Scene + (Setup, Switches).
4. Save the patch. It opens in the scene in which it was saved.

The effects themselves, their order and the tempo are the same in all scenes. For another effect in the same block use another patch.

## Footswitches

![Setup, Switches: what each footswitch does](img/switches.png)

From the start, switches 1 and 2 change the bank, 5 to 8 choose patch A to D, 4 is tap tempo (hold: tuner), hold 3 for the looper, and 7 and 8 together open MIDI control.

There are three sets: **Patch**, **Stomp** and **User**. Setup, Switches chooses which is in use, and PARA there opens their functions: one for a press, one for a hold, and one for two neighboring switches together.

| Function | Does |
|---|---|
| Ctrl 1 to 8 | turns the blocks on and off that the patch gave it; its light shows what the blocks do, however they were switched: the color of the first one that is on, yellow with all of them off, dark with no effect behind it |
| Scene 1 to 4, Scene +, Scene − | chooses a scene |
| Patch A to D, Patch +, Patch −, Bank +, Bank −, Banks | choose patches |
| Tap | tempo |
| Tuner, Looper, Drums, Drums +, Drums − | open or control these |
| FX loop | on and off |
| Pedal A/B | what the first expression pedal moves |
| MIDI | page for controlling other devices |

## Expression pedals

Each pedal can move up to three knobs, each with its own range. The built-in pedal has two sets, A and B: its toe switch changes between wah and volume. **Wah and volume are linked: one of the two is always on**, so a patch never goes silent because both are off.

Setup, Pedals: response curve and calibration. The second jack takes a pedal, or one or two footswitches.

## Tuner

![Tuner](img/tuner.png)

Open it with its footswitch function (from the start: hold footswitch 4). Knob 1 chooses if the pedal is muted, plays the plain guitar, or plays on with effects. Knob 2 chooses the tuning, knob 3 the pitch of A. PARA turns the strobe on: bands that drift right are sharp, left are flat; still means in tune.

Tunings: Standard, Drop D, Half step down, Whole step down, Drop C, Open G, Open D, Open E, DADGAD, 7 strings, Bass, 5-string bass.

## Drums

![Drums](img/drums.png)

DRUM starts and stops them; holding it opens the page. PARA chooses the style, pressing it goes to the next kind. Knobs: tempo, volume, and if the tempo follows the patch. The 100 styles have a fill every eighth bar.

## Looper

![Looper](img/looper.png)

Open it with its footswitch function (from the start: hold footswitch 3). The page shows how many seconds are left of how many, in red for the last ten. At the end of the room the recording closes and plays.

| Switch | Press | Hold |
|---|---|---|
| 1 | banks: change the patch while the loop plays | |
| 2 | half speed | backwards |
| 3 | drums | |
| 4 | tap tempo | tuner |
| 5 | undo the last layer | redo |
| 6 | record, play, overdub | |
| 7 | stop | clear |
| 8 | leave; the loop plays on | |

Knobs, first page: record level, place (before or after the effects), play level. Press PARA for the second page: length, with the drums, start by playing.

| Place | Normal, with undo | Long |
|---|---|---|
| Before effects | 90 s | 180 s |
| After effects | 45 s | 90 s |

"Before effects" records the dry guitar, so you can change the sound while the loop plays. "With the drums" makes loops whole beats long.

## Setup

![Setup, first page](img/setup.png)

GLOBAL opens it. PARA turns through the pages; where it says "Press PARA" there is another page behind.

| Page | Settings |
|---|---|
| Input | kind of guitar: Electric, Acoustic, Line; level -20 to +20 dB. The kind only sets how much the input loads the pickup (by the maker's figures 1 megohm, 4.7 megohms, 10 kilohms). A guitar with active electronics, or a pedal in between, sounds almost the same in all three; with a passive guitar Line is duller |
| Cab off | cabinet on or off for the left and the right output, for example one side to a real cabinet |
| USB rec | recording level; for each channel the sound with effects or the dry guitar |
| USB play | Aux In to USB, playback level, USB mode |
| Switches | set in use, bank switches, functions |
| Pedals | curve and calibration |
| Jack | what is plugged into the second pedal jack |
| MIDI in, MIDI out | sources and channels for the MIDI jacks and USB |
| Knobs | every knob of the patch on a MIDI channel of its own; drums follow or send start and stop |
| Clock | where the tempo comes from and where it is sent |
| Display | brightness, when it goes dark, home screen |
| Colors | seven schemes |
| Moving | sound on or silent while you reorder blocks |
| Global EQ | for all patches: low and high cut, two shelves, four bands |
| Reset | settings only; factory patches; everything |
| About | version |

**Reset cannot be undone.** "Factory patches" overwrites 01-A to 32-D. "Everything" also deletes your impulse responses and captures.

### Global EQ

![Global EQ](img/eq.png)

It works on all patches, for example to fit the pedal to a room. Setup, Global EQ, press PARA: PARA chooses the band; the knobs set frequency, gain and width; hold PARA switches it on and off.

### Input level

Play as hard as you ever will. The input meter should come near the top without OVER. All drives react to how strong the guitar arrives, so this setting shapes the feel of every patch.

### Hardware check

On any screen, hold **BACK and SAVE** until the page opens. Press every key and footswitch, turn every knob, move the pedals: each field turns green when it has answered. The lamps go through their colors. The page also tells if the firmware is whole, which boot loader is there, and why the pedal last started. Hold both keys again to leave.

## Recording and playing over USB

The pedal is a sound card with 44.1 kHz. Set your software to 44.1 kHz. You can record the finished sound, the dry guitar, or one of each side by side, and play sound from the computer through the pedal.

## Your own captures and impulse responses

- **Captures (NAM A2):** drop the file on the editor page, or Setup in the editor. There are ten places. Choose the effect **Captures** in the AMP block; its first knob chooses the place. **Set Gain by ear:** captures are made at very different levels. It starts at 34; if a clean one breaks up, turn it down, if a driven one stays thin, turn it up.
- **Impulse responses (WAV):** the same way, 20 places, at the end of the cabinet list.

Use only files you may use. Files from others have their own licenses; many may be played but not passed on.

## The editor

Open `AnalogRefactored editor.html` in Chrome or Edge, connect the pedal, press **Connect**. Only one program at a time can talk to the pedal. Nothing in the pedal's memory changes until you save.

| Page | What it does |
|---|---|
| Play | the patch on one page: click a block to edit it, double-click for on and off, drag to move it. Undo, redo, compare with the stored patch |
| Patches | all 256 places: copy, move, rename, to files and from files, back up everything |
| Catalog | every effect with a description, its knobs, its load and starting points; a click plays it at once in its block, Undo takes it back. Switch "Play on click" off to only read |
| Setup | the pedal's settings, global EQ as a curve, your captures and impulse responses |
| Firmware | install, go back, boot loader, recovery |

Turned knobs are heard at once. Before a stored patch is replaced, the old one is kept in the browser. "Look only" locks all changes.

The catalog says of every effect what it was inspired by, or that it is our own design.

The original maker's editor program is not made for this firmware: it finds the pedal, but then stops working. Use this one.

## The plugin

**Blank Board** brings the same effects into recording software, as VST3 and CLAP for 64-bit Windows. It starts with an empty board: put on any effect, any number of times, in any order, also side by side. It opens patch files of the pedal, captures and impulse responses. 128 parameters can be automated. The project keeps the whole board.

It is a download of its own, on the same page as the firmware. Close your recording software, copy the folder `Blank Board.vst3` to `C:\Program Files\Common Files\VST3`, or the folder `Blank Board` to `C:\Program Files\Common Files\CLAP`, and let the software look for new plugins. [How to build it](PLUGIN.md).

It adds 64 samples of delay at 44.1 kHz and 118 at 48 kHz, and tells the host so. Tested in one program (see [Status of testing](#status-of-testing)).

## MIDI

| Controller | Does |
|---|---|
| 0, then program change | bank: 0 = patches 01-A to 32-D, 1 = 33-A to 64-D |
| 7 | patch volume 0 to 100 |
| 11, 13 | first expression pedal 0 to 100; its set A or B |
| 16, 18, 20 | knobs 1 to 3, 0 to 100 |
| 17, 19, 21 | knobs 1 to 3, one step down (0 to 63) or up |
| 22, 23, 26 to 28 | bank down, up; with waiting for A to D |
| 24, 25 | patch down, up |
| 48 to 57 | on (64 to 127) and off: PRE, DST, AMP, NR, CAB, EQ, MOD, DLY, RVB, WAH |
| 58, 59, 92 | tuner, looper, drum page |
| 60 to 68 | looper: record, start by playing, play and stop, half speed, backwards, delete, record level, play level, place |
| 69 to 72, 76 to 79 | Ctrl 1 to 8 |
| 73, 74 | tempo: 73 = 0, then 74 = 40 to 127; or 73 = 1, then 74 = tempo less 128 |
| 75 | tap tempo |
| **80** | **scene: 0 to 3 = scene 1 to 4; 4 = next; 5 = previous** |
| 93 to 95 | drums: start and stop, style 0 to 99, volume |

**All knobs by MIDI** (Setup, Knobs): choose a channel. On it, controller number = first number of the block + place of the knob, counted from 0. The controller's 0 to 127 covers the knob's whole range.

| PRE | WAH | DST | AMP | NR | CAB | EQ | MOD | DLY | RVB | VOL |
|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 11 | 22 | 33 | 44 | 55 | 66 | 77 | 88 | 99 | 110 |

Example: the third knob of the AMP block is controller 35. Do not use this channel for anything else.

## Building a sound

1. Start with AMP and CAB. Choose a voice, set its gain, then a cabinet.
2. Put a drive in DST. Low-gain drives work into an amp that is just breaking up; fuzzes like a clean or slightly driven amp.
3. Some old fuzzes and boosters want the guitar plugged straight into them. If something stands before them, their knob **Pickup** recreates a guitar's coil.
4. NR behind high gain. DLY and RVB last. MOD before the amp for vintage swirl, behind it for a studio sound.
5. Without a guitar amplifier keep CAB on. Into a real guitar cabinet switch it off (Setup, Cab off).
6. Every effect has starting points in the editor's catalog. They were set by measurement, so trust your ears more.

### For bass

1. Compress first: Bass Comp goes by loudness, so all strings come out alike.
2. Keep the lows clean and drive the rest: Bass Split, Bass Grind or Double Grind. Turn Blend down, or raise the frequency of the split, if the ground gets thin.
3. Bass Pre and Six Bass shape the middle, Bass EQ has its bands where a bass lives.
4. Effects behind the amp take the lows out of a bass easily. Twin Chorus and Thicken have a Low Cut that leaves them alone.
5. For a mixer or headphones take Bass Direct without AMP and CAB. The bass patches are the last group of the factory patches.

### A thick lead sound

Put **Thicken** in MOD: up to four copies of the guitar, 2 to 50 ms late, each with its own level and place. Up to about 15 ms they add body and width; from about 30 ms you begin to hear a second player. DLY stays free for an echo behind it. Listen once in mono if the sound is going to be played that way; Smooth and Drift are there for that. The factory patch Memphis lead shows it.

What each effect does, with all versions and knobs, is in the [effects log](EFFECTS.md).

## Factory patches

All 128 with their blocks: [Factory patches](EFFECTS.md#factory-patches).

## If something goes wrong

| What you see | What to do |
|---|---|
| No sound | Volume knob; is the patch volume up; a tuner or volume pedal at its lowest; hold a block's button to see if AMP and CAB are on |
| Crackling, "Too much for the processor" | switch an effect off, or take a lighter one |
| OVER at the input | lower the guitar or the signal before the pedal |
| A patch sounds thin or different | it may use effects from other firmware: choose new ones for those blocks |
| The editor finds no pedal | close other programs, use Chrome or Edge, plug the cable in again |
| An update was interrupted | the pedal comes up in its update screen. Open the editor, Firmware, install the file again |
| The pedal does not start | switch it off, hold the two middle footswitches and PARA, switch it on, install the firmware from the editor |
| Not even the update screen comes up | see below |

**Leaving the update screen:** hold BACK for two seconds.

### Rescue over USB

If the screen stays dark and nothing answers, the pedal's processor can take a program over USB.

1. USB cable in, switch the pedal off and on.
2. Editor, Firmware, **If not even the updater starts**. Press **Start the updater** and choose "SE Blank RT Family" in the browser's list.
3. Install the firmware as usual. If only the boot loader is damaged, press **Start the firmware** instead and put the boot loader in again.

Nothing is written to the pedal until you press Install. The two buttons were tried on a real pedal that was sent into this state on purpose. That a pedal with a damaged start goes there by itself is what the processor's documentation says; it has not been tried.

## Status of testing

What is known, and what is not:

- **This edition**, with fifty-one voices, 13 captures and free cabinets: the author played all factory patches, voices, captures and effects of 1.1.0 and 1.1.1 on their pedal on 2026-12-28 and went through the screens, switches, scenes, drums, looper, resets, tuner, outputs, FX loop, USB sound and editor. What was found is corrected in 1.1.2, whose changes the author has tried as well, and in 1.1.3, whose one correction (no light for None) the author has seen working on the pedal. MIDI with real devices, the aux input and a second expression pedal are still to be tried.
- **The way back** to the maker's firmware V1.8.2 and to AnalogRefactored again was gone on the author's pedal, with this project's downloads and their manual alone: by the editor's page, and by the maker's own update program, which needs boot loader 1.1 or later (with 1.0 it stands still; the editor's page gets the pedal out of that). An installation cut off in the middle could be repeated.
- Tested on **one pedal**: installing, starting, all effects against calculated references, loads, scenes, patches, guitar input, headphones, USB sound.
- **Not tested yet:** other units and hardware revisions; the aux input and a second expression pedal; MIDI jacks with real devices; Mac and Linux.
- Effects that follow a circuit are compared with a **calculation** of that circuit, never with a physical pedal.
- The plugin was tested in one recording program on Windows.

## Where the sounds come from

- **Effects:** designed and written for this project. "Circuit model" in the effects log means that the program calculates how an analog circuit of that kind behaves, from publicly available technical information and our own analysis. No program code, recordings or artwork of other makers is in them.
- **Amplifier voices and built-in captures:** small neural networks that play what they have learned. Ten voices (Studio Amps) and the captures come from recordings of the author's own amplifiers and preamps, forty-one voices from captures and recordings by others who allow it: [NOTICES](../NOTICES.md) names them all. They have no connection with this project. The player and the training are our own.
- **Cabinets:** 15 are recorded: Jester's Brutal Pack 1.0 by Jester Dyne Productions (CC0 1.0). 55 are synthesized. IR: Darwin's Cat, darwinscat.com (CC BY 4.0). Both are shortened and made equally loud for the pedal.
- **Drums:** acoustic sounds from the Virtuosity Drums library (CC0 1.0); electronic sounds and all patterns are our own.

Names such as "Mid Drive" or "80s British" are our own descriptions of a kind of sound. They do not say that a sound equals any product. Where an effect takes its idea from, in general words, is in the [hints](HINTS.md). Products known for similar sounds belong to their owners, who have no connection with this project.

## License and notices

See [NOTICES](../NOTICES.md).
