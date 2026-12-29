# The firmware file

`build/image.py` writes it from nothing. All numbers are little endian.

## Head, 0x30 bytes

| At | Bytes | |
|---|---|---|
| 0x00 | 4 | `FRMW` |
| 0x04 | 4 | length of the file less 0x30 |
| 0x08 | 4 | 0, 3, 0, 8 |
| 0x0e | 1 | sum of all bytes behind the head |
| 0x10 | 6 | `GP-200` |
| 0x20 | 4 | 1, 2, `EX` |

Then eight words: place (from 0x30) and length of four parts.

## The parts

| Part | Goes to | What |
|---|---|---|
| 1 | flash 0x20000 | the program. Its first ten words tell the boot loader where the two pieces lie, how long they are and where they go: 140 KB fast memory from 0, the rest from 0x80000000. Vectors 8 to 10 hold a mark, a CRC-32 over both pieces, and what this firmware can do for the boot loader |
| 2 | flash 0x420000 | the effect library: head, eleven lists of places, one for each block, then the effects. A place from 0x80000000 on lies behind the program: the library's room of 2 MB is not enough for all |
| 3 | | cabinets: 90 entries of 72 bytes, then 4 KB for each of the 70 built-in ones |
| 4 | | 128 factory patches of 1 KB |

## An effect

Ten words first: 0, length, place and length of the code, place of the description (0x34), id, address of its fast memory, addresses of `ctl` and `proc`, and `aa 55 aa ff`. Then the description, 24 bytes for each knob (name, lowest, highest, step, start, place in the patch, role, pair, format), the names, the code. What follows the code goes into the large memory: parts of circuits that are only needed while a knob moves.

`firmware/engine/host.c` loads it; `build/effects.py` (`record`, `ROOMS`) writes it. Both have the same table of places.
