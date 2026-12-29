/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Where the capture player (amp.c with CAPTURE) takes its networks from: ten places of the user's in the firmware's capture store, then
 * the captures built into the image, which lie at the end of the effect library (SDRAM). One record: cap_t, made by editor/a2.js. Whatever is no whole record of ours plays the guitar dry. */
#define HU 16
#define WR 3
#define NFIR 48
#define USER 10
#ifndef BUILTIN
#define BUILTIN 0
#endif
#define NV (USER + BUILTIN)
typedef struct { float kw[WR * HU], ki[3], kb, ko, kd, fir[NFIR], dry, ob, lo[2], hi[2], level, make[9]; int32_t one, hu, rows; int16_t w[HU * HU * WR], d[HU], in[3][3 * HU], b[3 * HU], o[HU]; } net_t;
typedef struct { uint32_t magic, size, sum, from; char name[24]; net_t n; } cap_t;                /* from: written here, the place the copy came from */
#define CAP_MAGIC 0x3150434Fu                                                                    /* "OCP1" */
#define PACK_MAGIC 0x4B50434Fu                                                                   /* "OCPK" */
_Static_assert(sizeof(cap_t) == 2508 && sizeof(cap_t) <= 0x2000, "editor/a2.js writes this layout");
#include "a2.h"
typedef union { cap_t c; a2_t a; } place_t;                       /* a place holds one of ours or an A2 capture as it is */
static SLOW place_t mine[USER];
static SLOW cap_t none;
#ifdef __arm__
#define STORE(i) ((const cap_t *)((const void *(*)(int))0x8002155Du)(i))                          /* the firmware's look-up: address of a place's data in the flash; an empty place gives a piece of RAM */
#define LIBRARY ((const uint8_t *)0x813BA000u)
#else
const uint8_t *cap_store[USER], *cap_library;                                                     /* PC build: given by the test bench */
#define STORE(i) ((const cap_t *)(const void *)cap_store[i])
#define LIBRARY cap_library
#endif

static uint32_t sum_of(const cap_t *c)                                                            /* both kinds begin alike; size is one of the two when this is asked */
{
    const uint32_t *p = (const uint32_t *)(const void *)c->name;
    uint32_t s = 1;
    for (uint32_t i = 0; i < (c->size - 16) / 4; i++)
        s = (s << 5 | s >> 27) + p[i];
    return s;
}
static int whole(const cap_t *c) { return c->magic == A2_MAGIC ? c->size == sizeof(a2_t) && c->sum == sum_of(c) : c->magic == CAP_MAGIC && c->size == sizeof(cap_t) && (c->n.hu == 12 || c->n.hu == 16) && (c->n.rows == 2 || c->n.rows == 3) && c->sum == sum_of(c); }
/* copies the user's captures out of the flash; called from ctl only, where the firmware itself reads this store. A copy that is still good stays: one read per place instead of 2500 bytes */
static void fetch(void)
{
    for (int i = 0; i < USER; i++) {
        const cap_t *f = STORE(i);
        cap_t *c = &mine[i].c;
        const uint32_t from = (uint32_t)(uintptr_t)f;
        if ((f->magic != CAP_MAGIC || f->size != sizeof(cap_t)) && (f->magic != A2_MAGIC || f->size != sizeof(a2_t))) {
            c->magic = 0;
            continue;
        }
        if (c->magic == f->magic && c->from == from && c->sum == f->sum && whole(c))
            continue;
        const uint32_t *s = (const uint32_t *)(const void *)f;
        uint32_t *d = (uint32_t *)(void *)c;
        for (uint32_t k = 0; k < f->size / 4; k++) {
            d[k] = s[k];
            __asm__ volatile("" : : "r"(d) : "memory");
        }
        c->from = from;
        if (!whole(c))
            c->magic = 0;
    }
    zero((float *)(void *)&none, sizeof(none) / 4);
    none.n.dry = none.n.fir[0] = none.n.level = 1.0f, none.n.hu = 12, none.n.rows = 2;            /* a network of nothing but the direct path */
}
static net_t as_net;                                               /* what the common parts want to know of an A2 capture */
static const a2_t *A2OF(int v) { return v < USER && mine[v].a.magic == A2_MAGIC ? &mine[v].a : 0; }
static const net_t *NET(int v)
{
    if (A2OF(v))
        return &as_net;
    if (v < USER)
        return mine[v].c.magic == CAP_MAGIC ? &mine[v].c.n : &none.n;
    const uint32_t n = *(const uint32_t *)(const void *)(LIBRARY + 12);
    if (n < 0x1000 || n > 0x200000 || n & 3)
        return &none.n;
    const uint32_t *t = (const uint32_t *)(const void *)(LIBRARY + n - 12);                       /* magic, how many, where */
    if (t[0] != PACK_MAGIC || (uint32_t)(v - USER) >= t[1] || t[1] > 200 || t[2] & 3)
        return &none.n;
    const uint8_t *at = LIBRARY + t[2];                              /* behind the effects, or (from r25 on) behind our program, then as an address */
#ifdef __arm__
    if (t[2] >= 0x80000000u && t[2] < 0x803C0000u)
        at = (const uint8_t *)t[2];
    else
#endif
    if (t[2] > n || n - t[2] < t[1] * sizeof(cap_t))
        return &none.n;
    const cap_t *c = (const cap_t *)(const void *)at + (v - USER);
    return c->magic == CAP_MAGIC && c->size == sizeof(cap_t) ? &c->n : &none.n;
}
