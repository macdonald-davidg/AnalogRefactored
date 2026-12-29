/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The head of our block of code and data. It lies in the application's own part of the image, in the room of the original pictures and fonts, so the start code that brings the application from the flash into memory brings it too;
 * build/program.py puts a jump to boot() (engine/boot.c) where the original main was. */
#include "fw.h"
extern uint32_t _image_end;
__attribute__((section(".head"), used)) const struct { char magic[8]; const uint32_t *end; void (*go)(void); } HEAD = { "OUI0002", &_image_end, boot };
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) {
    char *a = d; const char *b = s; if (!(((uintptr_t)a | (uintptr_t)b) & 3)) for (; n >= 4; n -= 4, a += 4, b += 4) *(uint32_t *)(void *)a = *(const uint32_t *)(const void *)b;
    while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, __SIZE_TYPE__ n) {
    char *a = d; uint32_t w = (uint8_t)c * 0x01010101u; if (!((uintptr_t)a & 3)) for (; n >= 4; n -= 4, a += 4) *(uint32_t *)(void *)a = w;
    while (n--) *a++ = (char)c; return d; }
