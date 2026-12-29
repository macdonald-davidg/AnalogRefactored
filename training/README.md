# Training amplifier voices

How the voices in `sound/` were made, and how to make your own. Offline, on a PC with Linux and gcc; a graphics card is only of help for the first step.

A voice is a small recurrent network: an LSTM of 12 or 16 units whose input gate is tied to its forget gate, a direct path and a filter of 48 taps. `firmware/effects/fx/amp.c` plays it. It learns from what a capture (.nam) answers to test signals, or from recordings of an amplifier.

```
pip install numpy scipy torch neural-amp-modeler==0.13.0
export AMPS_HOME=~/amps GUITAR=guitar.wav SWEEP=input.wav
python training/material.py render Name.json       # {"name": "mine", "models": [{"file": "/path/a.nam", "c": [0.0]}]}
python training/material.py render2 Name.json
mkdir -p ~/amps/sets && cp Name.json ~/amps/sets/mine.json
python training/fit.py train mine --rows 3 --hidden 16 --tag cap --minutes 20
python training/pack.py voices.h "My voice=$HOME/amps/fit/mine-cap.npz"
```

- `GUITAR`: 90 seconds or more of clean electric guitar, dry, mono, 48 kHz, 16 or 24 bit. `SWEEP`: a signal as it is used for making captures, 48 kHz. Both are yours to choose and are not in here: the voices were trained with the author's own guitar and a customary capture signal.
- Several captures of one amplifier with its Gain at different places: list them all, `c` is the place of the knob from 0 to 1.
- `fit.py` says at the end how far the network is from the capture on playing it never heard, as a share of the energy.
- `pack.py` writes the table for `voices.h` or one of the `free_*.h`; the names and the number of voices belong into `data/effects.json`.

Of the voices of others, *Modern clean* is under the GPL: the capture it was learned from is in `sound/sources/`. The other captures lie where [NOTICES](../NOTICES.md) says. *Modern gain* was trained straight from recordings: positions 1, 2, 4, 5, 6, 8 and 10 of the Gain knob, everything else at 5, output of the power amplifier; 30 minutes.

Train only from what its maker allows you to use.
