/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What the formats (clap.c, vst3.c) and the window share: a board, and the messages between it and the page (ui/). */
#ifndef PLUG_H
#define PLUG_H
#include "board.h"
#define PLUG_NAME "Blank Board"
#define PLUG_VENDOR "AnalogRefactored"
#define PLUG_VERSION "1.1.2"
#define PLUG_ID "net.gp200redux.blankboard"
enum { UI_W = 1180, UI_H = 760, UI_MINW = 760, UI_MINH = 480 };
typedef struct plug {
    board_t *b; void *host;                                              /* the format's own */
    void (*turn)(struct plug *, int n, int what, float x);               /* a knob with a number was turned in the window: what 0 begins, 1 value, 2 ends */
    void (*names)(struct plug *); void (*dirty)(struct plug *);          /* the numbers mean other knobs now; something changed that the project should keep */
    unsigned seen, turned; int hello; double told;
} plug_t;
int plug_init(plug_t *); void plug_end(plug_t *);
char *plug_message(plug_t *, const char *text, size_t n);                /* from the page -> an answer or 0, freed with free() */
char *plug_news(plug_t *);                                               /* asked 30 times a second while the window is open: what the page should know, or 0 */
/* window.c: the window inside the host's */
typedef struct window window_t;
window_t *window_open(plug_t *, void *parent, int w, int h); void window_size(window_t *, int w, int h); void window_show(window_t *, int on); void window_close(window_t *); double window_scale(void);
#endif
