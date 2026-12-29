/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The board as a CLAP plugin. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#include "clap/clap.h"
#include "plug.h"
enum { OUTQ = 512 };
typedef struct { plug_t p; clap_plugin_t c; const clap_host_t *h; window_t *w; int uw, uh; double fs; struct { int n, what; float x; } q[OUTQ]; atomic_uint qi, qo; atomic_int active; } my_t;
#ifdef _WIN32
#define WINDOW_END if (m->w) window_close(m->w);
#else
#define WINDOW_END
#endif
#define ME(c) ((my_t *)(c)->plugin_data)
/* window -> host: turned knobs leave with the next block, or by flush */
static void turn(plug_t *p, int n, int what, float x) { my_t *m = p->host; unsigned i = atomic_load(&m->qi); if (i - atomic_load(&m->qo) >= OUTQ) return; m->q[i % OUTQ].n = n; m->q[i % OUTQ].what = what; m->q[i % OUTQ].x = x; atomic_store(&m->qi, i + 1); const clap_host_params_t *hp = m->h->get_extension(m->h, CLAP_EXT_PARAMS); if (hp && hp->request_flush) hp->request_flush(m->h); }
static void names(plug_t *p) { my_t *m = p->host; const clap_host_params_t *hp = m->h->get_extension(m->h, CLAP_EXT_PARAMS); if (hp && hp->rescan) hp->rescan(m->h, CLAP_PARAM_RESCAN_INFO | CLAP_PARAM_RESCAN_TEXT | CLAP_PARAM_RESCAN_VALUES); }
static void dirty(plug_t *p) { my_t *m = p->host; const clap_host_state_t *hs = m->h->get_extension(m->h, CLAP_EXT_STATE); if (hs && hs->mark_dirty) hs->mark_dirty(m->h); }
static void tell(my_t *m, const clap_output_events_t *o)
{
    if (!o) return; unsigned i = atomic_load(&m->qo), e = atomic_load(&m->qi);
    for (; i != e; i++) {
        int n = m->q[i % OUTQ].n; if (m->q[i % OUTQ].what == 1) { clap_event_param_value_t v; memset(&v, 0, sizeof v); v.header = (clap_event_header_t){ sizeof v, 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0 }; v.param_id = (clap_id)n; v.note_id = -1; v.port_index = v.channel = v.key = -1; v.value = m->q[i % OUTQ].x; o->try_push(o, &v.header); }
        else { clap_event_param_gesture_t g = { { sizeof g, 0, CLAP_CORE_EVENT_SPACE_ID, m->q[i % OUTQ].what ? CLAP_EVENT_PARAM_GESTURE_END : CLAP_EVENT_PARAM_GESTURE_BEGIN, 0 }, (clap_id)n }; o->try_push(o, &g.header); }
    }
    atomic_store(&m->qo, i);
}
static void hear(my_t *m, const clap_event_header_t *e) { if (e->space_id == CLAP_CORE_EVENT_SPACE_ID && e->type == CLAP_EVENT_PARAM_VALUE) { const clap_event_param_value_t *v = (const void *)e; if (v->param_id < AUTO) board_auto_put(m->p.b, (int)v->param_id, (float)v->value); } }

static bool c_init(const clap_plugin_t *c) { my_t *m = ME(c); if (plug_init(&m->p)) return false; m->p.host = m; m->p.turn = turn; m->p.names = names; m->p.dirty = dirty; return true; }
static void c_destroy(const clap_plugin_t *c) { my_t *m = ME(c); WINDOW_END plug_end(&m->p); free(m); }
static bool c_activate(const clap_plugin_t *c, double fs, uint32_t lo, uint32_t hi) { (void)lo; (void)hi; my_t *m = ME(c); int was = board_latency(m->p.b); m->fs = fs; board_start(m->p.b, fs); atomic_store(&m->active, 1); if (board_latency(m->p.b) != was) { const clap_host_latency_t *l = m->h->get_extension(m->h, CLAP_EXT_LATENCY); if (l && l->changed) l->changed(m->h); } return true; }
static void c_deactivate(const clap_plugin_t *c) { atomic_store(&ME(c)->active, 0); }
static bool c_start(const clap_plugin_t *c) { (void)c; return true; } static void c_stop(const clap_plugin_t *c) { (void)c; } static void c_reset(const clap_plugin_t *c) { board_reset(ME(c)->p.b); }
static clap_process_status c_process(const clap_plugin_t *c, const clap_process_t *pr)
{
    my_t *m = ME(c); double bpm = pr->transport && (pr->transport->flags & CLAP_TRANSPORT_HAS_TEMPO) ? pr->transport->tempo : 120; uint32_t n = pr->frames_count, at = 0, k = 0, ne = pr->in_events ? pr->in_events->size(pr->in_events) : 0;
    const clap_audio_buffer_t *ib = pr->audio_inputs_count ? pr->audio_inputs : 0, *ob = pr->audio_outputs_count ? pr->audio_outputs : 0; if (!ob || !ob->data32) return CLAP_PROCESS_ERROR;
    do {                                                                 /* events cut the block, so automation lands where it stands */
        uint32_t to = n; for (; k < ne; k++) { const clap_event_header_t *e = pr->in_events->get(pr->in_events, k); if (e->time > at && e->time < n) { to = e->time; break; } hear(m, e); }
        const float *in[2] = { 0 }; float *out[2] = { 0 }; int ni = ib && ib->data32 ? (int)(ib->channel_count > 2 ? 2 : ib->channel_count) : 0, no = (int)(ob->channel_count > 2 ? 2 : ob->channel_count); for (int i = 0; i < ni; i++) in[i] = ib->data32[i] + at; for (int i = 0; i < no; i++) out[i] = ob->data32[i] + at; board_process(m->p.b, in, ni, out, no, (int)(to - at), bpm); at = to;
    } while (at < n);
    tell(m, pr->out_events); return CLAP_PROCESS_CONTINUE;
}
static void c_main(const clap_plugin_t *c) { (void)c; }

static uint32_t ports_count(const clap_plugin_t *c, bool in) { (void)c; (void)in; return 1; }
static bool ports_get(const clap_plugin_t *c, uint32_t i, bool in, clap_audio_port_info_t *o) { (void)c; if (i) return false; memset(o, 0, sizeof *o); o->id = in ? 0 : 1; snprintf(o->name, sizeof o->name, "%s", in ? "Input" : "Output"); o->flags = CLAP_AUDIO_PORT_IS_MAIN; o->channel_count = 2; o->port_type = CLAP_PORT_STEREO; o->in_place_pair = in ? 1 : 0; return true; }
static const clap_plugin_audio_ports_t PORTS = { ports_count, ports_get };
static uint32_t lat_get(const clap_plugin_t *c) { return (uint32_t)board_latency(ME(c)->p.b); } static const clap_plugin_latency_t LAT = { lat_get };
static uint32_t tail_get(const clap_plugin_t *c) { return (uint32_t)(ME(c)->fs * 20); } static const clap_plugin_tail_t TAIL_ = { tail_get };

static uint32_t par_count(const clap_plugin_t *c) { (void)c; return AUTO; }
static bool par_info(const clap_plugin_t *c, uint32_t i, clap_param_info_t *o) { if (i >= AUTO) return false; memset(o, 0, sizeof *o); int u, q; o->id = i; o->flags = CLAP_PARAM_IS_AUTOMATABLE; if (!board_auto_of(ME(c)->p.b, (int)i, &u, &q)) o->flags |= 0; o->max_value = 1; board_auto_text(ME(c)->p.b, (int)i, 0, o->name, CLAP_NAME_SIZE, 1); return true; }
static bool par_value(const clap_plugin_t *c, clap_id i, double *v) { if (i >= AUTO) return false; *v = board_auto_get(ME(c)->p.b, (int)i); return true; }
static bool par_text(const clap_plugin_t *c, clap_id i, double v, char *t, uint32_t n) { if (i >= AUTO || !n) return false; int u, q; if (!board_auto_of(ME(c)->p.b, (int)i, &u, &q)) { snprintf(t, n, "%.4f", v); return true; } board_auto_text(ME(c)->p.b, (int)i, (float)v, t, (int)n, 0); return true; }
static bool par_un(const clap_plugin_t *c, clap_id i, const char *t, double *v)
{
    if (i >= AUTO) return false; int u, q; if (!board_auto_of(ME(c)->p.b, (int)i, &u, &q)) { char *e; *v = strtod(t, &e); return e != t && *v >= 0 && *v <= 1; }
    char a[128]; double best = 1e18; int hit = 0; char *e; double want = strtod(t, &e); int num = e != t; for (int k = 0; k <= 1000; k++) { board_auto_text(ME(c)->p.b, (int)i, (float)k / 1000, a, 128, 0); if (!strcmp(a, t)) { *v = k / 1000.; return true; } if (num) { char *f; double g = strtod(a, &f), d = g > want ? g - want : want - g; if (f != a && d < best) { best = d; *v = k / 1000.; hit = 1; } } } return hit;
}
static void par_flush(const clap_plugin_t *c, const clap_input_events_t *in, const clap_output_events_t *out) { my_t *m = ME(c); if (in) for (uint32_t i = 0; i < in->size(in); i++) hear(m, in->get(in, i)); tell(m, out); }
static const clap_plugin_params_t PARS = { par_count, par_info, par_value, par_text, par_un, par_flush };

static bool st_save(const clap_plugin_t *c, const clap_ostream_t *s) { char *t = board_text(ME(c)->p.b); if (!t) return false; size_t n = strlen(t), i = 0; while (i < n) { int64_t k = s->write(s, t + i, n - i); if (k <= 0) break; i += (size_t)k; } free(t); return i == n; }
static bool st_load(const clap_plugin_t *c, const clap_istream_t *s) { char *t = 0; size_t n = 0, cap = 0; for (;;) { if (n + 65536 > cap) { cap = cap * 2 + 65536; char *q = cap > 1u << 26 ? 0 : realloc(t, cap); if (!q) { free(t); return false; } t = q; } int64_t k = s->read(s, t + n, cap - n); if (k < 0) { free(t); return false; } if (!k) break; n += (size_t)k; } int r = n && !board_load(ME(c)->p.b, t, n); free(t); if (r) names(&ME(c)->p); return r; }
static const clap_plugin_state_t STATE_ = { st_save, st_load };

#ifdef _WIN32
static bool g_can(const clap_plugin_t *c, const char *api, bool fl) { (void)c; return !fl && !strcmp(api, CLAP_WINDOW_API_WIN32); }
static bool g_pref(const clap_plugin_t *c, const char **api, bool *fl) { (void)c; *api = CLAP_WINDOW_API_WIN32; *fl = false; return true; }
static bool g_make(const clap_plugin_t *c, const char *api, bool fl) { my_t *m = ME(c); if (!g_can(c, api, fl)) return false; if (!m->uw) { m->uw = (int)(UI_W * window_scale()); m->uh = (int)(UI_H * window_scale()); } return true; }
static void g_drop(const clap_plugin_t *c) { my_t *m = ME(c); if (m->w) window_close(m->w); m->w = 0; }
static bool g_scale(const clap_plugin_t *c, double s) { (void)c; (void)s; return false; }
static bool g_size(const clap_plugin_t *c, uint32_t *w, uint32_t *h) { *w = (uint32_t)ME(c)->uw; *h = (uint32_t)ME(c)->uh; return true; }
static bool g_can_size(const clap_plugin_t *c) { (void)c; return true; } static bool g_hints(const clap_plugin_t *c, clap_gui_resize_hints_t *h) { (void)c; memset(h, 0, sizeof *h); h->can_resize_horizontally = h->can_resize_vertically = true; return true; }
static bool g_adjust(const clap_plugin_t *c, uint32_t *w, uint32_t *h) { (void)c; if (*w < UI_MINW) *w = UI_MINW; if (*h < UI_MINH) *h = UI_MINH; return true; }
static bool g_set(const clap_plugin_t *c, uint32_t w, uint32_t h) { my_t *m = ME(c); m->uw = (int)w; m->uh = (int)h; if (m->w) window_size(m->w, m->uw, m->uh); return true; }
static bool g_parent(const clap_plugin_t *c, const clap_window_t *w) { my_t *m = ME(c); if (m->w) window_close(m->w); m->w = window_open(&m->p, w->win32, m->uw, m->uh); return m->w != 0; }
static bool g_trans(const clap_plugin_t *c, const clap_window_t *w) { (void)c; (void)w; return false; } static void g_title(const clap_plugin_t *c, const char *t) { (void)c; (void)t; }
static bool g_show(const clap_plugin_t *c) { if (ME(c)->w) window_show(ME(c)->w, 1); return true; } static bool g_hide(const clap_plugin_t *c) { if (ME(c)->w) window_show(ME(c)->w, 0); return true; }
static const clap_plugin_gui_t GUI = { g_can, g_pref, g_make, g_drop, g_scale, g_size, g_can_size, g_hints, g_adjust, g_set, g_parent, g_trans, g_title, g_show, g_hide };
#endif
static const void *c_ext(const clap_plugin_t *c, const char *id)
{
    (void)c; if (!strcmp(id, CLAP_EXT_AUDIO_PORTS)) return &PORTS; if (!strcmp(id, CLAP_EXT_LATENCY)) return &LAT; if (!strcmp(id, CLAP_EXT_TAIL)) return &TAIL_; if (!strcmp(id, CLAP_EXT_PARAMS)) return &PARS; if (!strcmp(id, CLAP_EXT_STATE)) return &STATE_;
#ifdef _WIN32
    if (!strcmp(id, CLAP_EXT_GUI)) return &GUI;
#endif
    return 0;
}
static const char *const FEAT[] = { CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_MULTI_EFFECTS, CLAP_PLUGIN_FEATURE_DISTORTION, CLAP_PLUGIN_FEATURE_STEREO, 0 };
static const clap_plugin_descriptor_t DESC = { CLAP_VERSION_INIT, PLUG_ID, PLUG_NAME, PLUG_VENDOR, "", "", "", PLUG_VERSION, "A blank pedalboard for guitar and bass", FEAT };
static uint32_t f_count(const clap_plugin_factory_t *f) { (void)f; return 1; } static const clap_plugin_descriptor_t *f_desc(const clap_plugin_factory_t *f, uint32_t i) { (void)f; return i ? 0 : &DESC; }
static const clap_plugin_t *f_make(const clap_plugin_factory_t *f, const clap_host_t *h, const char *id)
{
    (void)f; if (!clap_version_is_compatible(h->clap_version) || strcmp(id, PLUG_ID)) return 0; my_t *m = calloc(1, sizeof *m); if (!m) return 0; m->h = h; m->fs = 44100; m->c = (clap_plugin_t){ &DESC, m, c_init, c_destroy, c_activate, c_deactivate, c_start, c_stop, c_reset, c_process, c_ext, c_main }; return &m->c;
}
static const clap_plugin_factory_t FACT = { f_count, f_desc, f_make };
static bool e_init(const char *path) { (void)path; return true; } static void e_deinit(void) { } static const void *e_fact(const char *id) { return strcmp(id, CLAP_PLUGIN_FACTORY_ID) ? 0 : &FACT; }
CLAP_EXPORT const clap_plugin_entry_t clap_entry = { CLAP_VERSION_INIT, e_init, e_deinit, e_fact };
