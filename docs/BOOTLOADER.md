# The boot loader

128 KB at the start of the flash; the program in it is small. Source: `firmware/loader`, every function with its contract: [bootloader-contracts.md](bootloader-contracts.md). For users: [the manual](USER-MANUAL.md#the-analogrefactored-boot-loader-optional).

| Flash | What |
|---|---|
| 0x0 to 0x1fff | description of the flash chip and the settings the processor's ROM makes before the first instruction (`config.py`) |
| 0x2000 to 0x3fff | the start (`start.c`), with a check sum. One sector, so that a power cut can hurt it only while that one is written |
| 0x4000 to 0x5fff | the pedal's own record. **Never written** |
| 0x6000, 0x13000 | the updater, twice (`main.c`, `update.c`, `usb.c`, `flash.c`, `screen.c`) |
| 0x20000 on | the firmware |

**The start** sets up the memories, then decides: the updater if the three keys are held, if the firmware or the editor asked for it, or if the firmware is missing, damaged, or did not come up three times. Else the firmware, after its CRC-32 was checked. If the first copy of the updater is damaged it takes the second; if both are, it hands over to the processor's own USB loader. A watchdog brings it back from anywhere.

**Putting it in** is the firmware's work (`firmware/engine/bootarea.c`): only a file it knows, only after a question at the pedal that is answered by holding SAVE. A firmware built with `--no-boot` cannot do it.

**Rescue:** with nothing in the flash the processor waits on USB. The editor sends the updater, or the start, into its memory and runs it there; the flash stays as it is until you install something.

Tested in emulation with interrupted and damaged writes at many places. On a pedal: 0.4 to 1.1 were used on the author's; 1.0 was read back from it byte for byte. 1.1 takes updates from the maker's own program to the end, which 0.4 to 1.0 did not (V1.8.2, tried on the pedal; V1.1.2 to V1.8.0 in emulation).
