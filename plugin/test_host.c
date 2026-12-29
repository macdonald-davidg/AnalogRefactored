/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A small host for Windows, for tests: test_host.exe PLUGIN (.clap or .vst3 file) OUT.bmp . Loads it, plays, saves and loads its state, opens its window outside the screen and takes a picture of it. */
#define COBJMACROS
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "clap/clap.h"
#include "vst3_c_api.h"
static int bad; static void say(const char *w, int ok, double x) { printf("%s %s %g\n", ok ? "ok  " : "FAIL", w, x); fflush(stdout); bad += !ok; }
static const char STATE[] = "board 1\nmain 0 -3 0\nuse 1 01000103 1 50 50 50 0 0 0 0 0 0 0 0 0 0 0 0\nuse 2 01000154 1 1 50 0 50 50 50 0 0 50 0 0 0 0 0 0\nuse 3 0a010002 1 70 50 0 50 0 90 9000 0 0 0 0 0 0 0 0\nauto 0 1 0\n";
static void picture(HWND h, const char *f, double *part)
{
    RECT r; GetClientRect(h, &r); int w = r.right, n = r.bottom; HDC s = GetDC(0), d = CreateCompatibleDC(s); HBITMAP b = CreateCompatibleBitmap(s, w, n); SelectObject(d, b); PrintWindow(h, d, 2); BITMAPINFOHEADER i = { sizeof i, w, -n, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }; unsigned char *p = malloc((size_t)w * n * 4); GetDIBits(d, b, 0, (UINT)n, p, (BITMAPINFO *)&i, DIB_RGB_COLORS);
    BITMAPFILEHEADER h1 = { 0x4d42, (DWORD)(54 + w * n * 4), 0, 0, 54 }; FILE *o = fopen(f, "wb"); if (o) { fwrite(&h1, 14, 1, o); fwrite(&i, 40, 1, o); fwrite(p, 4, (size_t)w * n, o); fclose(o); } long lit = 0; for (long k = 0; k < (long)w * n; k++) lit += p[4 * k] + p[4 * k + 1] + p[4 * k + 2] > 300; *part = (double)lit / ((double)w * n); free(p); DeleteDC(d); ReleaseDC(0, s);
}
static void pump(int ms) { DWORD t = GetTickCount(); while (GetTickCount() - t < (DWORD)ms) { MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } Sleep(5); } }
static HWND frame_(int w, int h) { WNDCLASSW c = { .lpfnWndProc = DefWindowProcW, .hInstance = GetModuleHandleW(0), .lpszClassName = L"TestHost" }; RegisterClassW(&c); HWND f = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"TestHost", L"", WS_POPUP, -20000, 0, w, h, 0, 0, c.hInstance, 0); ShowWindow(f, SW_SHOWNOACTIVATE); return f; }
static float A[2][512], O[2][512]; static int at; static void tone(void) { for (int i = 0; i < 512; i++) A[0][i] = A[1][i] = .3f * sinf(6.2831853f * 220 * (float)(at++ % 48000) / 48000); } static float top(void) { float t = 0; for (int i = 0; i < 512; i++) t = fmaxf(t, fabsf(O[0][i])); return t; }

/* ---- CLAP */
static const void *h_ext(const clap_host_t *h, const char *i) { (void)h; (void)i; return 0; } static void h_no(const clap_host_t *h) { (void)h; }
static uint32_t none(const clap_input_events_t *l) { (void)l; return 0; } static const clap_event_header_t *noget(const clap_input_events_t *l, uint32_t i) { (void)l; (void)i; return 0; } static bool eat(const clap_output_events_t *l, const clap_event_header_t *e) { (void)l; (void)e; return true; }
static size_t sp; static int64_t rd(const clap_istream_t *s, void *b, uint64_t n) { (void)s; size_t l = sizeof STATE - 1 - sp; if (n > l) n = l; memcpy(b, STATE + sp, n); sp += n; return (int64_t)n; }
static void clap(HMODULE m, const char *bmp)
{
    const clap_plugin_entry_t *e = (void *)GetProcAddress(m, "clap_entry"); say("clap_entry", e != 0, 0); if (!e) return; e->init(""); const clap_plugin_factory_t *f = e->get_factory(CLAP_PLUGIN_FACTORY_ID); static const clap_host_t H = { CLAP_VERSION_INIT, 0, "test", "", "", "1", h_ext, h_no, h_no, h_no }; const clap_plugin_t *p = f->create_plugin(f, &H, f->get_plugin_descriptor(f, 0)->id); say("made", p && p->init(p), 0);
    const clap_plugin_state_t *st = p->get_extension(p, CLAP_EXT_STATE); clap_istream_t is = { 0, rd }; say("state read", st->load(p, &is), 0); const clap_plugin_params_t *pa = p->get_extension(p, CLAP_EXT_PARAMS); clap_param_info_t in; pa->get_info(p, 0, &in); printf("     parameter 1 is called \"%s\"\n", in.name); p->activate(p, 48000, 1, 512); p->start_processing(p);
    float *ip[2] = { A[0], A[1] }, *op[2] = { O[0], O[1] }; clap_audio_buffer_t ib = { ip, 0, 2, 0, 0 }, ob = { op, 0, 2, 0, 0 }; clap_input_events_t ie = { 0, none, noget }; clap_output_events_t oe = { 0, eat }; clap_process_t pr = { 0, 512, 0, &ib, &ob, 1, 1, &ie, &oe }; float t = 0; LARGE_INTEGER a, b, q; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&a); for (int i = 0; i < 400; i++) { tone(); p->process(p, &pr); t = fmaxf(t, top()); } QueryPerformanceCounter(&b); say("plays, highest", t > .01 && t < 4, t); say("per cent of the time it took", 1, (double)(b.QuadPart - a.QuadPart) / (double)q.QuadPart / (400 * 512 / 48000.) * 100);
    const clap_plugin_gui_t *g = p->get_extension(p, CLAP_EXT_GUI); uint32_t w, h; for (int k = 0; k < 2; k++) { g->create(p, CLAP_WINDOW_API_WIN32, false); g->get_size(p, &w, &h); HWND fr = frame_((int)w, (int)h); clap_window_t cw = { CLAP_WINDOW_API_WIN32, { 0 } }; cw.win32 = fr; say("window", g->set_parent(p, &cw), w); g->show(p); if (!k) { for (int i = 0; i < 60; i++) { tone(); p->process(p, &pr); pump(100); } double l; picture(fr, bmp, &l); say("something to see, share of light", l > .01 && l < .6, l); g->set_size(p, 900, 600); pump(300); } else pump(20); g->destroy(p); DestroyWindow(fr); pump(200); }          /* the second time it closes before the web view is there */
    p->stop_processing(p); p->deactivate(p); p->destroy(p); e->deinit(); pump(500);
}
/* ---- VST3 */
typedef struct { Steinberg_IBStream s; size_t at; } str_t; static Steinberg_tresult __stdcall s_q(void *t, const Steinberg_TUID i, void **o) { (void)t; (void)i; *o = 0; return Steinberg_kNoInterface; } static Steinberg_uint32 __stdcall s_r(void *t) { (void)t; return 1; }
static Steinberg_tresult __stdcall s_read(void *t, void *b, Steinberg_int32 n, Steinberg_int32 *g) { str_t *s = t; size_t l = sizeof STATE - 1 - s->at; if ((size_t)n > l) n = (Steinberg_int32)l; memcpy(b, STATE + s->at, (size_t)n); s->at += (size_t)n; if (g) *g = n; return 0; } static Steinberg_tresult __stdcall s_no(void) { return 1; }
static void vst(HMODULE m, const char *bmp)
{
    int (*init)(void) = (void *)GetProcAddress(m, "InitDll"); if (init) init(); Steinberg_IPluginFactory *(__stdcall *gf)(void) = (void *)GetProcAddress(m, "GetPluginFactory"); say("GetPluginFactory", gf != 0, 0); if (!gf) return; Steinberg_IPluginFactory *f = gf(); struct Steinberg_PClassInfo ci; f->lpVtbl->getClassInfo(f, 0, &ci); printf("     \"%s\"\n", ci.name);
    Steinberg_Vst_IComponent *c = 0; f->lpVtbl->createInstance(f, ci.cid, Steinberg_Vst_IComponent_iid, (void **)&c); say("made", c != 0, 0); c->lpVtbl->initialize(c, 0); Steinberg_Vst_IAudioProcessor *p = 0; Steinberg_Vst_IEditController *e = 0; c->lpVtbl->queryInterface(c, Steinberg_Vst_IAudioProcessor_iid, (void **)&p); c->lpVtbl->queryInterface(c, Steinberg_Vst_IEditController_iid, (void **)&e); say("processor and controller", p && e, 0);
    static Steinberg_IBStreamVtbl SV = { s_q, s_r, s_r, s_read, (void *)s_no, (void *)s_no, (void *)s_no }; str_t s = { { &SV }, 0 }; say("state read", !c->lpVtbl->setState(c, &s.s), 0); struct Steinberg_Vst_ParameterInfo pi; e->lpVtbl->getParameterInfo(e, 0, &pi); printf("     parameter 1 is called \"%ls\"\n", (wchar_t *)pi.title); struct Steinberg_Vst_ProcessSetup su = { 0, 0, 512, 48000 }; p->lpVtbl->setupProcessing(p, &su); c->lpVtbl->setActive(c, 1); p->lpVtbl->setProcessing(p, 1);
    float *ip[2] = { A[0], A[1] }, *op[2] = { O[0], O[1] }; struct Steinberg_Vst_AudioBusBuffers ib = { 2, 0, { ip } }, ob = { 2, 0, { op } }; struct Steinberg_Vst_ProcessData d = { 0, 0, 512, 1, 1, &ib, &ob, 0, 0, 0, 0, 0 }; float t = 0; for (int i = 0; i < 400; i++) { tone(); p->lpVtbl->process(p, &d); t = fmaxf(t, top()); } say("plays, highest", t > .01 && t < 4, t); say("late by", p->lpVtbl->getLatencySamples(p) == 118, p->lpVtbl->getLatencySamples(p));
    Steinberg_IPlugView *v = e->lpVtbl->createView(e, "editor"); struct Steinberg_ViewRect r; v->lpVtbl->getSize(v, &r); HWND fr = frame_(r.right, r.bottom); say("window", !v->lpVtbl->attached(v, fr, "HWND"), r.right); for (int i = 0; i < 60; i++) { tone(); p->lpVtbl->process(p, &d); pump(100); } double l; picture(fr, bmp, &l); say("something to see, share of light", l > .01 && l < .6, l); v->lpVtbl->removed(v); v->lpVtbl->release(v); DestroyWindow(fr); pump(200);
    p->lpVtbl->setProcessing(p, 0); c->lpVtbl->setActive(c, 0); e->lpVtbl->terminate(e); c->lpVtbl->terminate(c); p->lpVtbl->release(p); say("nothing holds it any more", (e->lpVtbl->release(e), c->lpVtbl->release(c)) == 0, 0); pump(500);
}
int main(int c, char **v) { if (c < 3) return 2; OleInitialize(0); SetProcessDPIAware(); HMODULE m = LoadLibraryA(v[1]); say("loads", m != 0, m ? 0 : GetLastError()); if (m) { if (strstr(v[1], ".clap")) clap(m, v[2]); else vst(m, v[2]); } puts(bad ? "FAILED" : "ALL OK"); return bad != 0; }
