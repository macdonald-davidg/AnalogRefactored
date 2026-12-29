/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The pedal's own program between the chip and the sound: start, flash, editor, front, effects, state, what keys and MIDI do. build/program.py puts it into the image and lets main (0x21ed4) lead here;
 * the other old addresses in ui/fw_api.h lead to our functions too, for the checks. */
#include "store.c"
#include "host.c"
#include "state.c"
#include "scenes.c"
#include "actions.c"
#include "speed.c"
#include "chip.c"
#include "bootarea.c"
#include "editor.c"
#include "panel.c"
#include "drv.c"
#include "usb.c"
#include "boot.c"
#include "reset.c"
