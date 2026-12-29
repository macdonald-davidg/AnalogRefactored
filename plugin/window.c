/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The plugin's window on Windows: a child of the host's with Microsoft's web view (WebView2) in it, showing the page of ui/. The page is inside the plugin and is laid out in %LOCALAPPDATA%\Blank Board, where its shelf is kept too; nothing is fetched from anywhere. */
#define COBJMACROS
#define CINTERFACE
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "WebView2.h"
#include "plug.h"
#define SITE L"board.example"
extern const unsigned char PAGE_[]; extern const unsigned PAGE_N; extern IMAGE_DOS_HEADER __ImageBase;
struct window { HWND h; plug_t *p; int refs, shut; ICoreWebView2Controller *c; ICoreWebView2 *v; wchar_t dir[MAX_PATH + 32]; const char *trouble; };
static void let(window_t *w) { if (!--w->refs) free(w); }

/* ---- the three answers the web view gives later. Each holds the window alive until then */
typedef struct { void *vt; LONG refs; window_t *w; } later_t;
static HRESULT STDMETHODCALLTYPE l_q(void *t, REFIID id, void **o) { (void)id; *o = t; InterlockedIncrement(&((later_t *)t)->refs); return S_OK; } static ULONG STDMETHODCALLTYPE l_add(void *t) { return (ULONG)InterlockedIncrement(&((later_t *)t)->refs); } static ULONG STDMETHODCALLTYPE l_rel(void *t) { later_t *l = t; LONG n = InterlockedDecrement(&l->refs); if (!n) { let(l->w); free(l); } return (ULONG)n; }
static void *later(window_t *w, void *vt) { later_t *l = calloc(1, sizeof *l); if (l) { l->vt = vt; l->refs = 1; l->w = w; w->refs++; } return l; }
static void trouble(window_t *w, const char *s) { w->trouble = s; if (!w->shut) InvalidateRect(w->h, 0, TRUE); }

static void post(window_t *w, char *s) { if (!s) return; if (w->v) { int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, 0, 0); wchar_t *u = malloc(sizeof *u * (size_t)n); if (u) { MultiByteToWideChar(CP_UTF8, 0, s, -1, u, n); ICoreWebView2_PostWebMessageAsString(w->v, u); free(u); } } free(s); }
static HRESULT STDMETHODCALLTYPE on_word(ICoreWebView2WebMessageReceivedEventHandler *t, ICoreWebView2 *v, ICoreWebView2WebMessageReceivedEventArgs *a)
{
    (void)v; window_t *w = ((later_t *)t)->w; LPWSTR s = 0; if (w->shut || FAILED(ICoreWebView2WebMessageReceivedEventArgs_TryGetWebMessageAsString(a, &s)) || !s) return S_OK;
    int n = WideCharToMultiByte(CP_UTF8, 0, s, -1, 0, 0, 0, 0); char *c = malloc((size_t)n + 1); if (c) { WideCharToMultiByte(CP_UTF8, 0, s, -1, c, n, 0, 0); c[n] = 0; char *r = plug_message(w->p, c, strlen(c)); if (w->shut) free(r); else post(w, r); free(c); } CoTaskMemFree(s); return S_OK;
}
static ICoreWebView2WebMessageReceivedEventHandlerVtbl WORD_ = { (void *)l_q, (void *)l_add, (void *)l_rel, on_word };
static HRESULT STDMETHODCALLTYPE on_new(ICoreWebView2NewWindowRequestedEventHandler *t, ICoreWebView2 *v, ICoreWebView2NewWindowRequestedEventArgs *a) { (void)t; (void)v; ICoreWebView2NewWindowRequestedEventArgs_put_Handled(a, TRUE); return S_OK; }
static ICoreWebView2NewWindowRequestedEventHandlerVtbl NEW_ = { (void *)l_q, (void *)l_add, (void *)l_rel, on_new };
static HRESULT STDMETHODCALLTYPE on_go(ICoreWebView2NavigationStartingEventHandler *t, ICoreWebView2 *v, ICoreWebView2NavigationStartingEventArgs *a) { (void)t; (void)v; LPWSTR u = 0; ICoreWebView2NavigationStartingEventArgs_get_Uri(a, &u); if (u) { if (wcsncmp(u, L"https://" SITE L"/", 8 + wcslen(SITE) + 1)) ICoreWebView2NavigationStartingEventArgs_put_Cancel(a, TRUE); CoTaskMemFree(u); } return S_OK; }          /* this page and no other */
static ICoreWebView2NavigationStartingEventHandlerVtbl GO_ = { (void *)l_q, (void *)l_add, (void *)l_rel, on_go };

static HRESULT STDMETHODCALLTYPE on_view(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *t, HRESULT r, ICoreWebView2Controller *c)
{
    window_t *w = ((later_t *)t)->w; if (w->shut) { if (c) ICoreWebView2Controller_Close(c); return S_OK; } if (FAILED(r) || !c) { trouble(w, "The window's web view did not start."); return S_OK; }
    ICoreWebView2Controller_AddRef(c); w->c = c; ICoreWebView2Controller_get_CoreWebView2(c, &w->v); RECT q; GetClientRect(w->h, &q); ICoreWebView2Controller_put_Bounds(c, q); ICoreWebView2Settings *s = 0; if (SUCCEEDED(ICoreWebView2_get_Settings(w->v, &s)) && s) { ICoreWebView2Settings_put_AreDefaultContextMenusEnabled(s, FALSE); ICoreWebView2Settings_put_AreDevToolsEnabled(s, FALSE); ICoreWebView2Settings_put_IsStatusBarEnabled(s, FALSE); ICoreWebView2Settings_put_IsZoomControlEnabled(s, FALSE); ICoreWebView2Settings3 *s3 = 0; if (SUCCEEDED(ICoreWebView2Settings_QueryInterface(s, &IID_ICoreWebView2Settings3, (void **)&s3)) && s3) { ICoreWebView2Settings3_put_AreBrowserAcceleratorKeysEnabled(s3, FALSE); ICoreWebView2Settings3_Release(s3); } ICoreWebView2Settings_Release(s); }
    EventRegistrationToken k; later_t *l = later(w, &WORD_); ICoreWebView2_add_WebMessageReceived(w->v, (void *)l, &k); l_rel(l); l = later(w, &NEW_); ICoreWebView2_add_NewWindowRequested(w->v, (void *)l, &k); l_rel(l); l = later(w, &GO_); ICoreWebView2_add_NavigationStarting(w->v, (void *)l, &k); l_rel(l);
    ICoreWebView2_3 *v3 = 0; if (FAILED(ICoreWebView2_QueryInterface(w->v, &IID_ICoreWebView2_3, (void **)&v3)) || !v3) { trouble(w, "Please update Microsoft Edge WebView2."); return S_OK; } ICoreWebView2_3_SetVirtualHostNameToFolderMapping(v3, SITE, w->dir, COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY_CORS); ICoreWebView2_3_Release(v3); ICoreWebView2_Navigate(w->v, L"https://" SITE L"/index.html"); return S_OK;
}
static ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl VIEW_ = { (void *)l_q, (void *)l_add, (void *)l_rel, on_view };
static HRESULT STDMETHODCALLTYPE on_env(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *t, HRESULT r, ICoreWebView2Environment *e)
{
    window_t *w = ((later_t *)t)->w; if (w->shut) return S_OK; if (FAILED(r) || !e) { trouble(w, "This window needs Microsoft Edge WebView2, which this computer does not have."); return S_OK; } later_t *l = later(w, &VIEW_); if (FAILED(ICoreWebView2Environment_CreateCoreWebView2Controller(e, w->h, (void *)l))) trouble(w, "The window's web view did not start."); l_rel(l); return S_OK;
}
static ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandlerVtbl ENV_ = { (void *)l_q, (void *)l_add, (void *)l_rel, on_env };

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b)
{
    window_t *w = (window_t *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (w) switch (m) {
    case WM_TIMER: if (w->v) post(w, plug_news(w->p)); return 0;
    case WM_SIZE: if (w->c) { RECT q; GetClientRect(h, &q); ICoreWebView2Controller_put_Bounds(w->c, q); } return 0;
    case WM_SETFOCUS: if (w->c) ICoreWebView2Controller_MoveFocus(w->c, COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC); return 0;
    case WM_PAINT: { PAINTSTRUCT s; HDC d = BeginPaint(h, &s); RECT q; GetClientRect(h, &q); HBRUSH k = CreateSolidBrush(RGB(13, 16, 18)); FillRect(d, &q, k); DeleteObject(k); if (w->trouble) { SetBkMode(d, TRANSPARENT); SetTextColor(d, RGB(244, 241, 232)); DrawTextA(d, w->trouble, -1, &q, DT_CENTER | DT_VCENTER | DT_SINGLELINE); } EndPaint(h, &s); return 0; }
    case WM_ERASEBKGND: return 1;
    }
    return DefWindowProcW(h, m, a, b);
}
/* the page as a file; written to a second name first, so that two plugins starting at once do not see half of it */
static int lay_out(wchar_t *dir, size_t n)
{
    wchar_t base[MAX_PATH], f[MAX_PATH + 64], g[MAX_PATH + 64]; if (FAILED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, base))) return -1; unsigned k = 2166136261u; for (unsigned i = 0; i < PAGE_N; i++) k = (k ^ PAGE_[i]) * 16777619u;
    swprintf(f, MAX_PATH, L"%ls\\Blank Board", base); CreateDirectoryW(f, 0); swprintf(dir, n, L"%ls\\Blank Board\\page-%08x", base, k); CreateDirectoryW(dir, 0); swprintf(f, MAX_PATH + 64, L"%ls\\index.html", dir); WIN32_FILE_ATTRIBUTE_DATA a; if (GetFileAttributesExW(f, GetFileExInfoStandard, &a) && a.nFileSizeLow == PAGE_N) return 0;
    swprintf(g, MAX_PATH + 64, L"%ls\\new-%lu-%lu", dir, GetCurrentProcessId(), GetCurrentThreadId()); HANDLE h = CreateFileW(g, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return -1; DWORD o = 0; BOOL ok = WriteFile(h, PAGE_, PAGE_N, &o, 0) && o == PAGE_N; CloseHandle(h); if (!ok || !MoveFileExW(g, f, MOVEFILE_REPLACE_EXISTING)) { DeleteFileW(g); return GetFileAttributesW(f) == INVALID_FILE_ATTRIBUTES ? -1 : 0; } return 0;
}
typedef HRESULT(STDAPICALLTYPE *env_fn)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions *, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *);
double window_scale(void) { HMODULE u = GetModuleHandleW(L"user32.dll"); UINT(WINAPI *f)(void) = u ? (UINT(WINAPI *)(void))(void *)GetProcAddress(u, "GetDpiForSystem") : 0; UINT d = f ? f() : 96; return d < 96 ? 1 : d / 96.0; }

window_t *window_open(plug_t *p, void *parent, int wd, int ht)
{
    static const wchar_t CLS[] = L"BlankBoardWindow"; HINSTANCE me = (HINSTANCE)&__ImageBase; WNDCLASSW c = { .lpfnWndProc = proc, .hInstance = me, .lpszClassName = CLS, .hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW) }; RegisterClassW(&c); CoInitializeEx(0, COINIT_APARTMENTTHREADED);
    window_t *w = calloc(1, sizeof *w); if (!w) return 0; w->p = p; w->refs = 1; p->hello = 0; w->h = CreateWindowExW(0, CLS, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, wd, ht, (HWND)parent, 0, me, 0); if (!w->h) { free(w); return 0; } SetWindowLongPtrW(w->h, GWLP_USERDATA, (LONG_PTR)w); SetTimer(w->h, 1, 33, 0);
    wchar_t dll[MAX_PATH + 32], data[MAX_PATH + 32], base[MAX_PATH]; GetModuleFileNameW(me, dll, MAX_PATH); wchar_t *s = wcsrchr(dll, L'\\'); if (s) s[1] = 0; wcscat(dll, L"WebView2Loader.dll"); HMODULE l = LoadLibraryExW(dll, 0, LOAD_WITH_ALTERED_SEARCH_PATH); env_fn go = l ? (env_fn)(void *)GetProcAddress(l, "CreateCoreWebView2EnvironmentWithOptions") : 0;
    if (!go) { trouble(w, "WebView2Loader.dll is missing beside the plugin."); return w; } if (lay_out(w->dir, MAX_PATH + 32) || FAILED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, base))) { trouble(w, "The page could not be written to the local application data."); return w; }
    swprintf(data, MAX_PATH + 32, L"%ls\\Blank Board\\view", base); later_t *e = later(w, &ENV_); HRESULT r = go(0, data, 0, (void *)e); l_rel(e); if (FAILED(r)) trouble(w, "This window needs Microsoft Edge WebView2, which this computer does not have."); return w;
}
void window_size(window_t *w, int wd, int ht) { SetWindowPos(w->h, 0, 0, 0, wd, ht, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); }
void window_show(window_t *w, int on) { ShowWindow(w->h, on ? SW_SHOWNA : SW_HIDE); if (w->c) ICoreWebView2Controller_put_IsVisible(w->c, on); }
void window_close(window_t *w) { w->shut = 1; w->p->hello = 0; KillTimer(w->h, 1); if (w->c) { ICoreWebView2Controller_Close(w->c); ICoreWebView2Controller_Release(w->c); w->c = 0; } if (w->v) { ICoreWebView2_Release(w->v); w->v = 0; } SetWindowLongPtrW(w->h, GWLP_USERDATA, 0); DestroyWindow(w->h); let(w); }
