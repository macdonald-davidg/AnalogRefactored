# Sound data

| In this repository | From |
|---|---|
| `sound/voices.h`: ten amplifier voices | recordings of the author's own amplifiers and preamps |
| `sound/free_*.h`: forty-one amplifier voices | captures and recordings by others under MIT, GPL-3.0 and CC BY 4.0: [NOTICES](../NOTICES.md) |
| `sound/drums/kit.bin` | Virtuosity Drums (CC0 1.0), and sounds made by formula |
| `sound/captures.pack`: 13 captures | the same |
| `sound/cabinets`: 15 recorded, names beginning with "Real" | Jester's Brutal Pack 1.0 by Jester Dyne Productions, CC0 1.0 |
| `sound/cabinets`: 55 synthesized | IR: Darwin's Cat, darwinscat.com, CC BY 4.0 |

The author's own pedal has more voices, captures and recorded cabinets. They were made in part from recordings of others and are not published. The factory patches name them: `data/substitutes.json` says which voice plays instead, `for_patches` in `sound/cabinets/cabinets.json` which cabinet (the one with the nearest frequency response).

## Your own

The easy way needs no build: drop captures (NAM, A2) and impulse responses (WAV) onto the editor. Ten and twenty places.

To build them in, make a folder and set `SOUND` to it:

| File | |
|---|---|
| `voices.h`, `free_*.h` | copy them from `sound/`, or leave them out |
| `drums/kit.bin` | copy it from `sound/` |
| `cabinets/cabinets.json` and WAV files | `{"cabinets": [70 entries], "for_patches": [70 numbers from 0]}`, an entry being `{"name": "at most 15 letters", "size": "1x12", "text": "...", "file": "a.wav"}` |
| `captures.pack` | captures of 2,508 bytes each, as `editor/a2.js` or the editor makes them |
| `more.json` | more amplifiers, in the form of `data/effects.json` |

Pass on only what its author allows you to pass on.
