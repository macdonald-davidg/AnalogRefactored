# AnalogRefactored

Free, open firmware for the GP-200 guitar processor. It replaces the whole program inside the pedal: every effect, every screen, the looper, the drums, the tuner, and the drivers underneath. All of it was written for this project, and none of the original firmware is in it.

With it come an editor that runs in your browser and, for recording, a plugin with the same effects.

> **Beta. Install at your own risk.** It has run on one pedal so far, the author's. Changing a pedal's firmware can make it unusable and may affect its warranty. You can go back to the original firmware. Read [Before you start](docs/USER-MANUAL.md#before-you-start).

AnalogRefactored is an independent project. It is not made, approved or supported by, or connected with, the maker of the pedal or any other company or person. See [NOTICES](NOTICES.md).

![Home screen](docs/img/home.png) ![Tuner](docs/img/tuner.png)

![The editor in the browser](docs/img/editor.png)

*Pictures from the firmware running in emulation, so the processor load reads 0.*

## What you get

**Sounds**
- **219 effects**, for guitar and bass: drives, fuzzes, compressors, wahs, modulation, delays, reverbs, pitch, synths and equalizers. More than 100 of them calculate an analog circuit part by part, and in many you can change the parts themselves: diodes, capacitors, supply voltage
- **51 amplifier voices and 13 captures** built in
- **Your own NAM captures:** 10 places for A2 files. The pedal runs the file's own small ("Lite") network, so the capture is not turned into a simpler model first. The editor only repacks it and evens out its level. It takes about 35 % of the processor. Older NAM files without that network cannot be loaded directly
- **70 cabinets**, and 20 places for your own impulse responses
- **128 factory patches** in 256 places

**Playing**
- **Scenes:** up to four states of one patch, changed at once and without a gap
- **Any order:** every block can stand anywhere in the chain
- **Looper** with undo and redo, half speed and reverse, in time with the drums if you like
- **Drums** in 100 styles, and a **tuner** with 12 tunings and a strobe view
- **Footswitches** and expression pedals set for each patch or for all, with lights that show what is really on

**Seeing what goes on**
- Processor load and total delay on the screen, and what each effect costs *before* you load it
- Input and output meters, values in words, a large stage view, seven color schemes

**With a computer**
- **Editor** in Chrome or Edge, nothing to install: play, edit, sort and back up patches, load captures and impulse responses, update the firmware
- **USB recording**, with the finished sound, the dry guitar, or one of each
- **Blank Board**, a plugin for recording software (VST3 and CLAP, 64-bit Windows): the same effects, amplifiers and cabinets, up to 64 at once, in any order and side by side. It opens the pedal's patch files, captures and impulse responses

**A boot loader of its own (optional)**
- **Works both ways:** it installs and starts this firmware and the maker's original firmware, and it takes updates from our editor and from the maker's own update program. Your first boot loader can be saved to a file and put back
- **Checks before it starts:** damaged or missing firmware, or firmware that fails to start three times, brings up the update screen instead of a dead pedal. Three keys bring it up at any time
- **Looks after itself:** the updater is there twice, and the second copy steps in if the first is damaged
- **Cannot be replaced behind your back:** somebody has to hold SAVE at the pedal, and only a boot loader it knows is accepted
- **Faster updates:** about half a minute, as only what has changed is sent

You do not need it to use the firmware. **Replacing a boot loader is the riskiest step there is:** do not switch off in those five seconds. For the worst case the editor has a [rescue over USB](docs/USER-MANUAL.md#rescue-over-usb).

## What it does not do

- It is for the **GP-200 only**. No other model has been tried: do not install it on one.
- Patches made with the original firmware use effects that are not in here. They play without those blocks, so save your old patches first.
- The maker's editor does not work with it. Use the one that comes with it.

[User manual](docs/USER-MANUAL.md) . [All effects](docs/EFFECTS.md) . [Hints](docs/HINTS.md) . [Our schematics](docs/schematics/README.md) . [Changelog](CHANGELOG.md)

## Install

Nothing has to be built. Download the ZIP under [Releases](../../releases): firmware, editor and manual are in it. Then follow [Installing](docs/USER-MANUAL.md#installing), step by step. The plugin is a ZIP of its own on the same page.

## Build

Linux, Python 3.10 or later, a C compiler for the PC, the Arm GNU toolchain 14.2:

```
python3 -m venv .venv && . .venv/bin/activate && pip install -r requirements.txt
export ARM_TOOLCHAIN=/path/to/arm-gnu-toolchain-14.2.rel1-x86_64-arm-none-eabi/bin
python -m build firmware      # out/AnalogRefactored_1.1.3.bin
python -m build editor        # out/AnalogRefactored editor.html
```

More, also the boot loader and the plugin: [docs/BUILDING.md](docs/BUILDING.md).

## What is where

| Folder | |
|---|---|
| `firmware/engine` | drivers, audio, chain, scenes, looper, drums, tuner, MIDI, USB |
| `firmware/ui` | the screens |
| `firmware/effects` | effects written by hand; `sdk/` what they share |
| `firmware/circuits` | circuits as short descriptions (`specs/`), the generator (`kit.py`), its output (`gen/`) |
| `firmware/loader` | the boot loader |
| `firmware/contracts` | what each function needs, gives, touches, and does on failure |
| `editor`, `plugin` | the browser editor; the VST3 and CLAP plugin |
| `data` | all effects with knobs and texts; the factory patches |
| `training` | how amplifier voices are trained from captures |
| `sound` | amplifier voices, captures, cabinets, drum sounds: [docs/SOUND.md](docs/SOUND.md) |
| `build` | the build |
| `docs` | manual, effects, schematics, contracts, how images and the boot loader are made |

## Status

**Beta, version 1.1.3.** It runs on the author's pedal. The author has played the factory patches, voices, captures and effects there, and has gone through the screens, switches, scenes, looper, drums, tuner, USB sound and editor.

**Not tried yet:** a second pedal or another hardware revision, MIDI with real devices, the aux input, a second expression pedal, and the editor on Mac and Linux. The circuits are compared with calculations, never with a physical pedal. More under [Status of testing](docs/USER-MANUAL.md#status-of-testing).

Reports from other pedals help most: [tell what happened](../../issues/new/choose), also if all is well.

## License

Copyright 2026 David G MacDonald. Program: [GPL-3.0-or-later](LICENSE). Documents, drawings, the author's own amplifier voices and captures: [CC BY-SA 4.0](LICENSE-DOCS). Forty-one amplifier voices, cabinets and drums: MIT, GPL-3.0, CC BY 4.0 and CC0 1.0, by others. The name AnalogRefactored is not licensed: please give a changed version another one. Details and other people's parts: [NOTICES](NOTICES.md). Taking part: [CONTRIBUTING](CONTRIBUTING.md).

Each source file names its license in its first lines. What cannot carry such a line (JSON, lists, contracts, build settings) belongs to the program, but for the sound data and the lettering (`fonts/`, SIL Open Font License 1.1).

The program was written with the help of an AI system, under the direction of its author.

## Support

The firmware is free, and stays free. If you appreciate the work I've done and want to buy me a coffee or a beer for my ongoing efforts: Cash App **`$GreatMrE`** / Venmo **`@GreatMrE`**
