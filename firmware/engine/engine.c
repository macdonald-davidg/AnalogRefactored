/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Looper, drums, tuner, MIDI in and the audio frame in one piece. */
#include "looper.c"
#include "drums.c"
#include "tuner.c"
#include "midi.c"
#ifndef SIM
#include "frame.c"
#endif
