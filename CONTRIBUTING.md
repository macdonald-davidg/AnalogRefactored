# Taking part

Reports from other pedals are worth most: which hardware revision, what you did, what happened. The About page under Setup shows the version.

## Rules

- **Your own work.** No code, pictures, recordings or drawings of others, unless their license allows it and you say so in [NOTICES](NOTICES.md). Nothing taken out of the original firmware.
- **No brand, product or artist names** in effects, voices, patches, comments or file names. Describe the sound.
- **Say what was tested,** how, and what was not. Emulation is not a pedal.
- **Every function has a contract** ([docs/CONTRACTS.md](docs/CONTRACTS.md)).
- What you contribute comes under the project's licenses ([README](README.md#license)).

Before you send something: `python -m build check` must say that nothing is missing, and `python -m build firmware` must work.

## A new circuit

1. Write `firmware/circuits/specs/NAME.py`: parts, versions, knobs, netlist. The head of `firmware/circuits/kit.py` explains the lines; take a similar one as a start.
2. `python firmware/circuits/kit.py quick NAME` writes the C file and compares it with an exact, slow simulation of the same circuit.
3. Add it to `data/effects.json`: a free `id`, the block, texts, and the knobs in the order of the C file's `P_...` list.
4. Write its contracts, then build.

## A new effect by hand

Two functions in one C file, with `#include "../sdk/fx.h"`:

- `ctl(params, word)`: the effect comes into its place; start from rest at these knobs. A knob that moves later does not call it.
- `proc(buffer, frames, params, key, enable, beat)`: 64 frames, left and right in turn, at 44.1 kHz. Read the knobs anew in each call.

No memory but its own static variables, no calls outside the file. A block of 64 frames lasts 1.45 ms, and the whole chain has to fit into it.
