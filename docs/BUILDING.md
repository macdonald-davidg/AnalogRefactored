# Building

Tried on Ubuntu 24.04. Everything goes to `out/`.

## What you need

- Python 3.10 or later with `numpy`, `scipy`, `capstone` (`pip install -r requirements.txt`)
- `gcc` for the PC
- [Arm GNU toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) 14.2.rel1, `arm-none-eabi`. Set `ARM_TOOLCHAIN` to its `bin` folder. Another version will work or not, but gives other code

## Commands

| Command | Makes |
|---|---|
| `python -m build firmware` | `AnalogRefactored_VERSION.bin`, the file the editor installs. `--version 1.2.3` sets the number; `--no-boot` leaves out the part that can write a boot loader |
| `python -m build loader` | `loader/`: boot loader, updater, programs for the rescue over USB |
| `python -m build editor` | `AnalogRefactored editor.html`, one file, with the boot loader and the rescue inside. Chrome or Edge |
| `python -m build plugin` | the plugin for Windows: [PLUGIN.md](PLUGIN.md) |
| `python -m build docs` | `docs/EFFECTS.md` and the contracts' pages |
| `python -m build circuits` | `firmware/circuits/gen/*.c` anew from the descriptions |
| `python -m build check` | builds nothing; checks that circuits and contracts fit the sources |

The same sources give the same bytes.

## How the firmware is put together

1. `build/effects.py` compiles every effect of `data/effects.json` for the place its block has in the memory. Flags are per effect: they were chosen by measuring. `+order` hands the assembler text to `build/order.py`, which puts instructions into an order the processor waits less with; the result of the calculation stays the same bit for bit.
2. `build/tables.py` writes what the screens say about the effects.
3. `build/program.py` compiles engine and screens and lays the first part of the image.
4. `build/cabinets.py` makes the table of cabinets, `build/image.py` the patches and the whole file: [IMAGE.md](IMAGE.md).

## Other parts that are made

| File | Made by |
|---|---|
| `firmware/ui/gen/font.h` | `firmware/ui/gen_font.py` (needs Pillow) |
| `firmware/loader/gen/screen.h` | `firmware/loader/picture.py` (needs Pillow) |
| `firmware/engine/gen/patterns.h` | `firmware/engine/pattern_gen.py` from `patterns.txt` |
| `firmware/engine/gen/tuner_fir.h` | `firmware/engine/tuner_gen.py` |
| `sound/drums/kit.bin` | `firmware/engine/drum_kit.py fetch`, then `build` (needs soundfile) |
| `docs/schematics/*.svg` | `firmware/circuits/schematic.py all` (needs Node and elkjs) |

## Installing what you built

With the editor, page Firmware: [the manual](USER-MANUAL.md#installing). It says "unknown" about a file whose check sum it does not know; that is what your own build is. Keep a way back at hand, first of all a file of the firmware you have now.
