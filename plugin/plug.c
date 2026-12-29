/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Messages of the page: "hello" | "add ID AT" | "drop UID" | "move UID TO" | "change UID ID" | "set UID PLACE VALUE" | "hold UID PLACE" | "let UID PLACE" | "main WHAT VALUE" | "auto N UID PLACE" (UID 0: free it) | "file UID NAME64 DATA64" | "load TEXT".
 * To the page: "text TEXT" (board_text), "new UID" (after add), "m IN OUT CPU OVER DEAD LATENCY RATE", "no WORDS". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plug.h"
int plug_init(plug_t *p) { memset(p, 0, sizeof *p); p->b = board_new(); return p->b ? 0 : -1; }
void plug_end(plug_t *p) { board_free(p->b); p->b = 0; }
static char *said(const char *a, const char *b) { size_t n = strlen(a), m = b ? strlen(b) : 0; char *s = malloc(n + m + 1); if (s) { memcpy(s, a, n); if (m) memcpy(s + n, b, m); s[n + m] = 0; } return s; }
static char *whole(plug_t *p) { p->seen = board_changes(p->b); p->turned = board_turned(p->b); char *t = board_text(p->b), *s = said("text ", t); free(t); return s; }
static size_t un64(const char *s, size_t n, unsigned char *o, size_t cap) { size_t m = 0; unsigned v = 0; int k = 0; for (size_t i = 0; i < n; i++) { int c = s[i], d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1; if (d < 0) break; v = v << 6 | (unsigned)d; if ((k += 6) >= 8) { k -= 8; if (m == cap) return cap + 1; o[m++] = (unsigned char)(v >> k); } } return m; }
static float value(const char *s) { float v = 0; char c[48]; size_t i = 0; for (; s[i] && s[i] != ' ' && i < 47; i++) c[i] = s[i]; c[i] = 0; int neg = c[0] == '-'; const char *q = c + neg; float f = 1; for (; *q >= '0' && *q <= '9'; q++) v = v * 10 + (float)(*q - '0'); if (*q == '.') for (q++; *q >= '0' && *q <= '9'; q++) f *= .1f, v += f * (float)(*q - '0'); return neg ? -v : v; }          /* the page writes plain numbers with a point; the system's language does not matter here */
char *plug_message(plug_t *p, const char *t, size_t n)
{
    board_t *b = p->b; int u, a, m = 0; unsigned id; (void)n;
    if (!strcmp(t, "hello")) { p->hello = 1; return whole(p); }
    if (!strncmp(t, "load ", 5)) { if (board_load(b, t + 5, strlen(t + 5))) return said("no ", "This is not a board."); if (p->names) p->names(p); if (p->dirty) p->dirty(p); return whole(p); }
    if (sscanf(t, "set %d %d %n", &u, &a, &m) == 2 && m) { float v = value(t + m); if (board_set(b, u, a, v)) return 0; int k = board_auto_find(b, u, a); if (k >= 0 && p->turn) p->turn(p, k, 1, board_auto_get(b, k)); else if (p->dirty) p->dirty(p); if (a == BK) return whole(p); return 0; }
    if (sscanf(t, "hold %d %d", &u, &a) == 2 || sscanf(t, "let %d %d", &u, &a) == 2) { int k = board_auto_find(b, u, a); if (k >= 0 && p->turn) p->turn(p, k, *t == 'h' ? 0 : 2, board_auto_get(b, k)); return 0; }
    if (sscanf(t, "main %d %n", &a, &m) == 1 && m) { board_main(b, a, value(t + m)); if (p->dirty) p->dirty(p); return 0; }
    int ok = -1; char c[32] = "";
    if (sscanf(t, "add %x %d", &id, &a) == 2) { ok = board_add(b, id, a); if (ok > 0) snprintf(c, sizeof c, "new %d", ok); }
    else if (sscanf(t, "drop %d", &u) == 1) ok = board_drop(b, u); else if (sscanf(t, "move %d %d", &u, &a) == 2) ok = board_move(b, u, a); else if (sscanf(t, "change %d %x", &u, &id) == 2) ok = board_change(b, u, id);
    else if (sscanf(t, "auto %d %d %d", &m, &u, &a) == 3) ok = a >= 0 && a <= BK ? board_auto(b, m, u, a) : -1;
    else if (sscanf(t, "file %d %n", &u, &m) == 1 && m) { const char *nm = t + m, *d = strchr(nm, ' '); if (d) { unsigned char name[65], *q = malloc(0x2001); size_t k = un64(nm, (size_t)(d - nm), name, 64); name[k > 64 ? 64 : k] = 0; if (q) { size_t l = un64(d + 1, strlen(d + 1), q, 0x2000); ok = l <= 0x2000 ? board_file(b, u, (char *)name, q, l) : -1; free(q); } } }
    if (ok < 0) return said("no ", "That did not work."); if (p->names) p->names(p); if (p->dirty) p->dirty(p); return c[0] ? said(c, 0) : whole(p);
}
char *plug_news(plug_t *p)
{
    if (!p->hello) return 0; if (board_changes(p->b) != p->seen || (board_turned(p->b) != p->turned && ++p->told > 2)) { p->told = 0; return whole(p); }
    bmeter_t m; board_meter(p->b, &m); char c[120]; snprintf(c, sizeof c, "m %d %d %d %d %d %d %d", (int)(m.in * 1e6f), (int)(m.out * 1e6f), (int)(m.cpu * 100), m.over, m.dead, board_latency(p->b), (int)board_rate(p->b)); return said(c, 0);
}
