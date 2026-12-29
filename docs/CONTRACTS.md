# Contracts of functions and data

Every function that runs on the pedal, in the firmware and in the boot loader, has a contract. This page says what one is, where it stands and how it stays true.

## What a contract says

| Word | Meaning |
|---|---|
| **needs** | the caller's duty: what must hold before the call. "nothing" means it may be called with anything of its type. The function need not check it, unless *fails* says so |
| **gives** | what holds afterwards, and the value returned |
| **touches** | everything it changes: memory, registers, flash, what goes out on USB. What is not named stays as it was |
| **fails** | what it does when something goes wrong: a bad message, a full queue, a write that does not hold. "never" means there is nothing that can go wrong while *needs* holds |

Rules for writing one:
- It says what the code does, not what was meant. When code and contract differ, look for the mistake in both.
- One line for each word, plain language, units given (volts, dB, ms, frames, bytes).
- A function that is an interrupt, or runs inside one, says so under *needs* ("the audio interrupt", "the main loop").
- Shared memory between an interrupt and the main loop is named under *touches*.

### The contract of an effect

All effects share two functions whose frame is always the same; their contracts add what is their own.

- `ctl(params, word)`: called by the main loop while the sound is faded out, once when the effect comes into its place. Everything starts from rest, at these knobs, without a glide. `word` is the length of a beat in ms, for the cabinet the address of the chosen samples.
- `proc(buf, n, params, key, enable, beat)`: called by the audio interrupt for each block of 64 frames, left and right in turn. `params` are the live knobs, read anew in each block (a knob that moves calls nothing else). `key` is the guitar before the chain. It must keep within the block's time, use no memory but its own, and recover by itself: each checks its state or its output for numbers that are none or far too large and then starts from rest.

## Where they stand

| Part | Contracts in | Page to read |
|---|---|---|
| Firmware: engine, screens | `firmware/contracts/engine__*.txt`, `ui__*.txt` | [engine](contracts/engine.md), [ui](contracts/ui.md) |
| Effects written by hand | `firmware/contracts/effects__*.txt` | [effects](contracts/effects.md) |
| Circuits written by `kit.py` | `firmware/contracts/circuits__gen__*.txt` | [circuits](contracts/circuits.md) |
| Boot loader (ours) | in the source itself, `firmware/loader/*.c` | [bootloader-contracts](bootloader-contracts.md) |
| Tables and variables of the firmware | the sources' own comments | [data](contracts/data.md) |

The firmware's contracts stand beside the sources and not in them, so that writing them could not change the program: the images stay the same to the byte. The boot loader is new and has them where they are nearest, before each function.

## How they stay true

Each line in `firmware/contracts/` holds a fingerprint of its function (the first eight digits of the SHA-256 of its text without comments and spacing). When the function changes, the fingerprint no longer fits.

- `python firmware/contracts/contracts.py check`: every function has a contract, none is older than its function, none is left over. The boot loader's build refuses to go on without one.
- `python firmware/contracts/contracts.py compiled`: builds the program and asks the compiler which functions are really in it. Each must have a contract. This is the proof that the tool that finds functions in the sources misses none. The only ones without are the compiler's four helpers for whole number division.
- `python firmware/contracts/contracts.py again FILE name …`: the function changed and its contract was read again and still holds. This is a statement by the one who types it, not something the tool can know.
- `python firmware/contracts/contracts.py docs`: writes the pages under `docs/contracts/`.

What a contract does not do: nothing proves by machine that the words and the code agree.
