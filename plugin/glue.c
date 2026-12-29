/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* One effect for the board: build.py writes this file once for each, with its name in place of @K@ */
#include <stdlib.h>
#include <string.h>
#include "wasm-rt.h"
#include "fx@K@.h"
#include "board.h"
struct w2c_env { int x; };
typedef struct { w2c_fx@K@ m; uint32_t at; } use_t;
extern int board_wasm(void);
void *fx_@K@_make(void)
{
    use_t *u = board_wasm() ? calloc(1, sizeof *u) : 0; if (!u) return 0;
#if @ENV@
    static struct w2c_env e; wasm2c_fx@K@_instantiate(&u->m, &e);
#else
    wasm2c_fx@K@_instantiate(&u->m);
#endif
    wasm_rt_memory_t *M = w2c_fx@K@_memory(&u->m); u->at = (*w2c_fx@K@_0x5F_heap_base(&u->m) + 15) & ~15u; if (M->size < (uint64_t)u->at + 8192 && wasm_rt_grow_memory(M, 1) == (uint32_t)-1) { free(u); return 0; } return u;
}
void fx_@K@_drop(void *v) { use_t *u = v; if (u) { wasm2c_fx@K@_free(&u->m); free(u); } }
char *fx_@K@_mem(void *v) { return (char *)w2c_fx@K@_memory(&((use_t *)v)->m)->data; }
#define AT(o) (fx_@K@_mem(u) + u->at + (o))
void fx_@K@_ctl(void *v, const float *p, uint32_t word)
{
    use_t *u = v; memcpy(AT(0), p, 60); memcpy(AT(64), &word, 4);
#if @NCTL@ == 2
    w2c_fx@K@_ctl(&u->m, u->at, u->at + 64);
#else
    w2c_fx@K@_ctl(&u->m, u->at);
#endif
}
void fx_@K@_proc(void *v, float *b, const float *p, const float *key, int on, uint32_t beat)
{
    use_t *u = v; uint8_t e = (uint8_t)on; memcpy(AT(0), p, 60); memcpy(AT(64), &beat, 4); memcpy(AT(68), &e, 1); memcpy(AT(1024), b, 512); memcpy(AT(2048), key, 512);
#define U1 u->at + 1024, 64, u->at
#if @NPROC@ == 6
    w2c_fx@K@_proc(&u->m, U1, u->at + 2048, u->at + 68, u->at + 64);
#elif @NPROC@ == 5
    w2c_fx@K@_proc(&u->m, U1, u->at + 2048, u->at + 68);
#elif @NPROC@ == 4
    w2c_fx@K@_proc(&u->m, U1, u->at + 2048);
#else
#error an effect with other arguments
#endif
    memcpy(b, AT(1024), 512);
}
uint32_t fx_@K@_room(void *v, uint32_t n) { wasm_rt_memory_t *M = w2c_fx@K@_memory(&((use_t *)v)->m); uint32_t p = (uint32_t)wasm_rt_grow_memory(M, (n + 65535) >> 16); return p == (uint32_t)-1 ? 0 : p << 16; }
uint32_t fx_@K@_sym(void *v, int n)
{
    use_t *u = v; (void)u; (void)n;
    @SYMS@
    return 0;
}
