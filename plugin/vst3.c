/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The board as a VST3 plugin: one object is processor and controller both. Against Steinberg's C interface (vst3_c_api.h). */
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vst3_c_api.h"
#include "plug.h"
#define S(n) Steinberg_##n
#define V(n) Steinberg_Vst_##n
#define STD SMTG_STDMETHODCALLTYPE
typedef S(tresult) R; enum { OK = 0 }; static const R NO = S(kNoInterface), BAD = S(kInvalidArgument), NOT = S(kNotImplemented); static const R FALSE_ = 1;
static const S(TUID) CID = SMTG_INLINE_UID(0x7B1E4C52, 0x9D3A4F06, 0xA8D15E27, 0x3C90B7F4);
static int is(const S(TUID) a, const S(TUID) b) { return !memcmp(a, b, 16); }
static void wide(S(char16) *t, const char *s, int n) { int i = 0; for (; s[i] && i < n - 1; i++) t[i] = (unsigned char)s[i]; t[i] = 0; }
typedef struct my { V(IComponent) c; V(IAudioProcessor) a; V(IEditController) e; V(IProcessContextRequirements) r; atomic_int refs; plug_t p; V(IComponentHandler) *h; double fs; int out1; } my_t;
#define FROM(f, t) ((my_t *)((char *)(t) - offsetof(my_t, f)))

static R query(my_t *m, const S(TUID) id, void **o)
{
    *o = 0; if (is(id, S(FUnknown_iid)) || is(id, S(IPluginBase_iid)) || is(id, V(IComponent_iid))) *o = &m->c; else if (is(id, V(IAudioProcessor_iid))) *o = &m->a; else if (is(id, V(IEditController_iid))) *o = &m->e; else if (is(id, V(IProcessContextRequirements_iid))) *o = &m->r;
    if (!*o) return NO; atomic_fetch_add(&m->refs, 1); return OK;
}
static S(uint32) drop(my_t *m) { int n = atomic_fetch_sub(&m->refs, 1) - 1; if (!n) { if (m->h) m->h->lpVtbl->release(m->h); plug_end(&m->p); free(m); } return (S(uint32))n; }
#define UNKNOWN(f) static R STD f##_q(void *t, const S(TUID) i, void **o) { return query(FROM(f, t), i, o); } static S(uint32) STD f##_add(void *t) { return (S(uint32))atomic_fetch_add(&FROM(f, t)->refs, 1) + 1; } static S(uint32) STD f##_rel(void *t) { return drop(FROM(f, t)); }
UNKNOWN(c) UNKNOWN(a) UNKNOWN(e) UNKNOWN(r)

/* ---- the window's side of a turned knob */
static void turn(plug_t *p, int n, int what, float x) { my_t *m = p->host; if (!m->h) return; if (!what) m->h->lpVtbl->beginEdit(m->h, (V(ParamID))n); else if (what == 1) m->h->lpVtbl->performEdit(m->h, (V(ParamID))n, x); else m->h->lpVtbl->endEdit(m->h, (V(ParamID))n); }
static void names(plug_t *p) { my_t *m = p->host; if (m->h) m->h->lpVtbl->restartComponent(m->h, V(RestartFlags_kParamTitlesChanged) | V(RestartFlags_kParamValuesChanged)); }
static void dirty(plug_t *p) { my_t *m = p->host; V(IComponentHandler2) *h = 0; if (m->h && !m->h->lpVtbl->queryInterface(m->h, V(IComponentHandler2_iid), (void **)&h) && h) { h->lpVtbl->setDirty(h, 1); h->lpVtbl->release(h); } }

/* ---- component */
static R STD c_init(void *t, struct S(FUnknown) *x) { (void)t; (void)x; return OK; } static R STD c_term(void *t) { (void)t; return OK; }
static R STD c_ctl(void *t, S(TUID) id) { (void)t; (void)id; return NOT; } static R STD c_mode(void *t, V(IoMode) m) { (void)t; (void)m; return NOT; }
static S(int32) STD c_buses(void *t, V(MediaType) k, V(BusDirection) d) { (void)t; (void)d; return k == V(MediaTypes_kAudio); }
static R STD c_bus(void *t, V(MediaType) k, V(BusDirection) d, S(int32) i, struct V(BusInfo) *b) { my_t *m = FROM(c, t); if (k != V(MediaTypes_kAudio) || i || d < 0 || d > 1) return BAD; memset(b, 0, sizeof *b); b->mediaType = k; b->direction = d; b->channelCount = m->out1 & (d ? 2 : 1) ? 1 : 2; wide(b->name, d ? "Output" : "Input", 128); b->busType = V(BusTypes_kMain); b->flags = V(BusInfo_BusFlags_kDefaultActive); return OK; }
static R STD c_route(void *t, struct V(RoutingInfo) *i, struct V(RoutingInfo) *o) { (void)t; (void)i; (void)o; return NOT; }
static R STD c_act(void *t, V(MediaType) k, V(BusDirection) d, S(int32) i, S(TBool) s) { (void)t; (void)s; return k == V(MediaTypes_kAudio) && !i && d >= 0 && d <= 1 ? OK : BAD; }
static R STD c_active(void *t, S(TBool) on) { my_t *m = FROM(c, t); if (on) board_start(m->p.b, m->fs); return OK; }
static R STD c_set(void *t, struct S(IBStream) *s)
{
    my_t *m = FROM(c, t); if (!s) return BAD; char *d = 0; size_t n = 0, cap = 0;
    for (;;) { if (n + 65536 > cap) { cap = cap * 2 + 65536; char *q = cap > 1u << 26 ? 0 : realloc(d, cap); if (!q) { free(d); return FALSE_; } d = q; } S(int32) k = 0; R r = s->lpVtbl->read(s, d + n, (S(int32))(cap - n), &k); if (k <= 0 || (r != OK && r != FALSE_)) break; n += (size_t)k; }
    int bad = !n || board_load(m->p.b, d, n); free(d); if (!bad) names(&m->p); return bad ? FALSE_ : OK;
}
static R STD c_get(void *t, struct S(IBStream) *s) { my_t *m = FROM(c, t); if (!s) return BAD; char *d = board_text(m->p.b); if (!d) return FALSE_; size_t n = strlen(d), i = 0; while (i < n) { S(int32) k = 0; if (s->lpVtbl->write(s, d + i, (S(int32))(n - i), &k) || k <= 0) break; i += (size_t)k; } free(d); return i == n ? OK : FALSE_; }
static V(IComponentVtbl) CV = { c_q, c_add, c_rel, c_init, c_term, c_ctl, c_mode, c_buses, c_bus, c_route, c_act, c_active, c_set, c_get };

/* ---- processor */
static R STD a_arr(void *t, V(SpeakerArrangement) *i, S(int32) ni, V(SpeakerArrangement) *o, S(int32) no) { my_t *m = FROM(a, t); if (ni != 1 || no != 1) return FALSE_; int mi = i[0] == V(SpeakerArr_kMono), mo = o[0] == V(SpeakerArr_kMono); if ((!mi && i[0] != V(SpeakerArr_kStereo)) || (!mo && o[0] != V(SpeakerArr_kStereo))) return FALSE_; m->out1 = mi | mo << 1; return OK; }
static R STD a_arr_get(void *t, V(BusDirection) d, S(int32) i, V(SpeakerArrangement) *s) { if (i || d < 0 || d > 1) return BAD; *s = FROM(a, t)->out1 & (d ? 2 : 1) ? V(SpeakerArr_kMono) : V(SpeakerArr_kStereo); return OK; }
static R STD a_can(void *t, S(int32) k) { (void)t; return k == 0 ? OK : FALSE_; } static S(uint32) STD a_lat(void *t) { return (S(uint32))board_latency(FROM(a, t)->p.b); }
static R STD a_setup(void *t, struct V(ProcessSetup) *s) { my_t *m = FROM(a, t); if (s->symbolicSampleSize) return FALSE_; m->fs = s->sampleRate; board_start(m->p.b, m->fs); return OK; } static R STD a_on(void *t, S(TBool) s) { my_t *m = FROM(a, t); if (s) board_reset(m->p.b); return OK; }
static R STD a_run(void *t, struct V(ProcessData) *d)
{
    my_t *m = FROM(a, t); struct V(IParameterChanges) *q = d->inputParameterChanges; int nq = q ? q->lpVtbl->getParameterCount(q) : 0, n = d->numSamples, at = 0; if (nq > AUTO) nq = AUTO; int pos[AUTO] = { 0 }; struct V(IParamValueQueue) *qs[AUTO]; for (int i = 0; i < nq; i++) qs[i] = q->lpVtbl->getParameterData(q, i);
    double bpm = d->processContext && (d->processContext->state & V(ProcessContext_StatesAndFlags_kTempoValid)) ? d->processContext->tempo : 120;
    int have = d->numOutputs > 0 && d->outputs && d->outputs[0].Steinberg_Vst_AudioBusBuffers_channelBuffers32 && n > 0;
    do {                                                                 /* cut where automation stands */
        int to = n; for (int i = 0; i < nq; i++) if (qs[i]) for (;;) { S(int32) o = 0; V(ParamValue) v = 0; if (pos[i] >= qs[i]->lpVtbl->getPointCount(qs[i]) || qs[i]->lpVtbl->getPoint(qs[i], pos[i], &o, &v)) break; if (have && o > at && o < n) { if (o < to) to = o; break; } board_auto_put(m->p.b, (int)qs[i]->lpVtbl->getParameterId(qs[i]), (float)v); pos[i]++; }
        if (have) { const float *in[2] = { 0 }; float *out[2] = { 0 }; int ni = 0, no = d->outputs[0].numChannels > 2 ? 2 : d->outputs[0].numChannels; if (d->numInputs > 0 && d->inputs && d->inputs[0].Steinberg_Vst_AudioBusBuffers_channelBuffers32) { ni = d->inputs[0].numChannels > 2 ? 2 : d->inputs[0].numChannels; for (int i = 0; i < ni; i++) in[i] = d->inputs[0].Steinberg_Vst_AudioBusBuffers_channelBuffers32[i] + at; }
            for (int i = 0; i < no; i++) out[i] = d->outputs[0].Steinberg_Vst_AudioBusBuffers_channelBuffers32[i] + at; board_process(m->p.b, in, ni, out, no, to - at, bpm); }
        at = to;
    } while (at < n);
    if (have) d->outputs[0].silenceFlags = 0; return OK;
}
static S(uint32) STD a_tail(void *t) { return (S(uint32))(FROM(a, t)->fs * 20); }
static V(IAudioProcessorVtbl) AV = { a_q, a_add, a_rel, a_arr, a_arr_get, a_can, a_lat, a_setup, a_on, a_run, a_tail };
static S(uint32) STD r_need(void *t) { (void)t; return V(IProcessContextRequirements_Flags_kNeedTempo); } static V(IProcessContextRequirementsVtbl) RV = { r_q, r_add, r_rel, r_need };

/* ---- the window */
typedef struct { S(IPlugView) v; atomic_int refs; my_t *m; window_t *w; S(IPlugFrame) *f; int uw, uh; } view_t;
static R STD v_q(void *t, const S(TUID) id, void **o) { view_t *v = t; *o = 0; if (!is(id, S(FUnknown_iid)) && !is(id, S(IPlugView_iid))) return NO; atomic_fetch_add(&v->refs, 1); *o = v; return OK; }
static S(uint32) STD v_add(void *t) { return (S(uint32))atomic_fetch_add(&((view_t *)t)->refs, 1) + 1; }
#ifdef _WIN32
#define SHUT(v) do { if ((v)->w) window_close((v)->w); (v)->w = 0; } while (0)
#else
#define SHUT(v) (void)(v)
#endif
static S(uint32) STD v_rel(void *t) { view_t *v = t; int n = atomic_fetch_sub(&v->refs, 1) - 1; if (!n) { SHUT(v); drop(v->m); free(v); } return (S(uint32))n; }
static R STD v_can(void *t, S(FIDString) k) { (void)t;
#ifdef _WIN32
    return !strcmp(k, "HWND") ? OK : FALSE_;
#else
    (void)k; return FALSE_;
#endif
}
static R STD v_at(void *t, void *par, S(FIDString) k) { view_t *v = t; if (v_can(t, k)) return FALSE_; SHUT(v);
#ifdef _WIN32
    v->w = window_open(&v->m->p, par, v->uw, v->uh);
#else
    (void)par;
#endif
    return v->w ? OK : FALSE_; }
static R STD v_off(void *t) { SHUT((view_t *)t); return OK; } static R STD v_wheel(void *t, float d) { (void)t; (void)d; return FALSE_; } static R STD v_key(void *t, S(char16) k, S(int16) c, S(int16) m) { (void)t; (void)k; (void)c; (void)m; return FALSE_; }
static R STD v_size(void *t, struct S(ViewRect) *r) { view_t *v = t; *r = (struct S(ViewRect)){ 0, 0, v->uw, v->uh }; return OK; }
static R STD v_sized(void *t, struct S(ViewRect) *r) { view_t *v = t; v->uw = r->right - r->left; v->uh = r->bottom - r->top;
#ifdef _WIN32
    if (v->w) window_size(v->w, v->uw, v->uh);
#endif
    return OK; }
static R STD v_focus(void *t, S(TBool) s) { (void)t; (void)s; return OK; } static R STD v_frame(void *t, struct S(IPlugFrame) *f) { ((view_t *)t)->f = f; return OK; } static R STD v_can_size(void *t) { (void)t; return OK; }
static R STD v_fit(void *t, struct S(ViewRect) *r) { (void)t; if (r->right - r->left < UI_MINW) r->right = r->left + UI_MINW; if (r->bottom - r->top < UI_MINH) r->bottom = r->top + UI_MINH; return OK; }
static S(IPlugViewVtbl) VV = { v_q, v_add, v_rel, v_can, v_at, v_off, v_wheel, v_key, v_key, v_size, v_sized, v_focus, v_frame, v_can_size, v_fit };

/* ---- controller */
static R STD e_init(void *t, struct S(FUnknown) *x) { (void)t; (void)x; return OK; } static R STD e_term(void *t) { my_t *m = FROM(e, t); if (m->h) { m->h->lpVtbl->release(m->h); m->h = 0; } return OK; }
static R STD e_comp(void *t, struct S(IBStream) *s) { (void)t; (void)s; return OK; }          /* one object: it has the state already */
static R STD e_state(void *t, struct S(IBStream) *s) { (void)t; (void)s; return OK; } static S(int32) STD e_count(void *t) { (void)t; return AUTO; }
static R STD e_info(void *t, S(int32) i, struct V(ParameterInfo) *p) { my_t *m = FROM(e, t); if (i < 0 || i >= AUTO) return BAD; memset(p, 0, sizeof *p); char c[128]; p->id = (V(ParamID))i; board_auto_text(m->p.b, i, 0, c, 128, 1); wide(p->title, c, 128); wide(p->shortTitle, c, 128); p->flags = V(ParameterInfo_ParameterFlags_kCanAutomate); return OK; }
static R STD e_str(void *t, V(ParamID) i, V(ParamValue) v, V(String128) s) { my_t *m = FROM(e, t); if (i >= AUTO) return BAD; char c[128]; int u, q; if (board_auto_of(m->p.b, (int)i, &u, &q)) board_auto_text(m->p.b, (int)i, (float)v, c, 128, 0); else snprintf(c, 128, "%.4f", v); wide(s, c, 128); return OK; }
static R STD e_val(void *t, V(ParamID) i, V(TChar) *s, V(ParamValue) *v)
{
    my_t *m = FROM(e, t); if (i >= AUTO) return BAD; char a[128], c[128]; int k = 0, u, q; for (; s[k] && k < 127; k++) a[k] = (char)s[k]; a[k] = 0; char *f; double want = strtod(a, &f); int num = f != a; if (!board_auto_of(m->p.b, (int)i, &u, &q)) { if (!num || want < 0 || want > 1) return FALSE_; *v = want; return OK; }
    double best = 1e18; int hit = 0; for (k = 0; k <= 1000; k++) { board_auto_text(m->p.b, (int)i, (float)k / 1000, c, 128, 0); if (!strcmp(c, a)) { *v = k / 1000.; return OK; } if (num) { double g = strtod(c, &f), d = g > want ? g - want : want - g; if (f != c && d < best) { best = d; *v = k / 1000.; hit = 1; } } } return hit ? OK : FALSE_;
}
static V(ParamValue) STD e_plain(void *t, V(ParamID) i, V(ParamValue) v) { (void)t; (void)i; return v; }
static V(ParamValue) STD e_now(void *t, V(ParamID) i) { return i < AUTO ? board_auto_get(FROM(e, t)->p.b, (int)i) : 0; } static R STD e_put(void *t, V(ParamID) i, V(ParamValue) v) { if (i >= AUTO) return BAD; board_auto_put(FROM(e, t)->p.b, (int)i, (float)v); return OK; }
static R STD e_handler(void *t, struct V(IComponentHandler) *h) { my_t *m = FROM(e, t); if (m->h == h) return OK; if (m->h) m->h->lpVtbl->release(m->h); m->h = h; if (h) h->lpVtbl->addRef(h); return OK; }
static struct S(IPlugView) *STD e_view(void *t, S(FIDString) n) { my_t *m = FROM(e, t); if (!n || strcmp(n, "editor")) return 0; view_t *v = calloc(1, sizeof *v); if (!v) return 0; v->v.lpVtbl = &VV; atomic_init(&v->refs, 1); v->m = m; atomic_fetch_add(&m->refs, 1); v->uw = UI_W; v->uh = UI_H;
#ifdef _WIN32
    v->uw = (int)(UI_W * window_scale()); v->uh = (int)(UI_H * window_scale());
#endif
    return &v->v; }
static V(IEditControllerVtbl) EV = { e_q, e_add, e_rel, e_init, e_term, e_comp, e_state, e_state, e_count, e_info, e_str, e_val, e_plain, e_plain, e_now, e_put, e_handler, e_view };

/* ---- factory */
static R STD f_q(void *t, const S(TUID) id, void **o) { *o = 0; if (!is(id, S(FUnknown_iid)) && !is(id, S(IPluginFactory_iid)) && !is(id, S(IPluginFactory2_iid)) && !is(id, S(IPluginFactory3_iid))) return NO; *o = t; return OK; }
static S(uint32) STD f_ref(void *t) { (void)t; return 1; }
static R STD f_info(void *t, struct S(PFactoryInfo) *i) { (void)t; memset(i, 0, sizeof *i); strcpy(i->vendor, PLUG_VENDOR); i->flags = S(PFactoryInfo_FactoryFlags_kUnicode); return OK; } static S(int32) STD f_n(void *t) { (void)t; return 1; }
static R STD f_1(void *t, S(int32) i, struct S(PClassInfo) *c) { (void)t; if (i) return BAD; memset(c, 0, sizeof *c); memcpy(c->cid, CID, 16); c->cardinality = 0x7fffffff; strcpy(c->category, "Audio Module Class"); strcpy(c->name, PLUG_NAME); return OK; }
static R STD f_2(void *t, S(int32) i, struct S(PClassInfo2) *c) { (void)t; if (i) return BAD; memset(c, 0, sizeof *c); memcpy(c->cid, CID, 16); c->cardinality = 0x7fffffff; strcpy(c->category, "Audio Module Class"); strcpy(c->name, PLUG_NAME); strcpy(c->subCategories, "Fx|Guitar"); strcpy(c->vendor, PLUG_VENDOR); strcpy(c->version, PLUG_VERSION); strcpy(c->sdkVersion, "VST 3.8.0"); return OK; }
static R STD f_w(void *t, S(int32) i, struct S(PClassInfoW) *c) { (void)t; if (i) return BAD; memset(c, 0, sizeof *c); memcpy(c->cid, CID, 16); c->cardinality = 0x7fffffff; strcpy(c->category, "Audio Module Class"); wide(c->name, PLUG_NAME, 64); strcpy(c->subCategories, "Fx|Guitar"); wide(c->vendor, PLUG_VENDOR, 64); wide(c->version, PLUG_VERSION, 64); wide(c->sdkVersion, "VST 3.8.0", 64); return OK; }
static R STD f_make(void *t, S(FIDString) cid, S(FIDString) iid, void **o)
{
    (void)t; *o = 0; if (memcmp(cid, CID, 16)) return NO; my_t *m = calloc(1, sizeof *m); if (!m || plug_init(&m->p)) { free(m); return FALSE_; } m->c.lpVtbl = &CV; m->a.lpVtbl = &AV; m->e.lpVtbl = &EV; m->r.lpVtbl = &RV; atomic_init(&m->refs, 1); m->fs = 44100; m->p.host = m; m->p.turn = turn; m->p.names = names; m->p.dirty = dirty;
    R r = query(m, *(const S(TUID) *)(const void *)iid, o); drop(m); return r;
}
static R STD f_ctx(void *t, struct S(FUnknown) *x) { (void)t; (void)x; return OK; }
static S(IPluginFactory3Vtbl) FV = { f_q, f_ref, f_ref, f_info, f_n, f_1, f_make, f_2, f_w, f_ctx }; static S(IPluginFactory3) FACTORY = { &FV };
#ifdef _WIN32
#define OUT_ __declspec(dllexport)
OUT_ int InitDll(void) { return 1; } OUT_ int ExitDll(void) { return 1; }
#else
#define OUT_ __attribute__((visibility("default")))
OUT_ int ModuleEntry(void *h) { (void)h; return 1; } OUT_ int ModuleExit(void) { return 1; }
#endif
OUT_ S(IPluginFactory) *STD GetPluginFactory(void) { return (S(IPluginFactory) *)&FACTORY; }
