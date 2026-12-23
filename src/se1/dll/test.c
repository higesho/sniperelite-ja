/* テスト版だけの機能（SEJP_TEST）
 *  窓の名前を「SEJP-TEST <pid>」にする。SniperElite_JP\cmd.txt の命令を実行する。Present でバックバッファを BMP に保存する */
#ifdef SEJP_TEST
#define COBJMACROS
#include "sejp.h"
#include <winsock.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include "minhook/include/MinHook.h"
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "ole32.lib")

int g_en; char g_level[16]; static wchar_t g_want[64]; static volatile int g_hit, g_new; static HWND g_hwnd; static char g_title[64]; static FILE *g_log, *g_drawn; static CRITICAL_SECTION g_cs;
void glog(const char *fmt, ...)
{
    va_list a; EnterCriticalSection(&g_cs);
    if (!g_log) { char p[MAX_PATH]; sprintf(p, "%slog.txt", g_dir); g_log = fopen(p, "w"); }
    if (g_log) { fprintf(g_log, "%lu ", GetTickCount()); va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc(10, g_log); fflush(g_log); }
    LeaveCriticalSection(&g_cs);
}
static volatile LONG g_shot; static char g_name[MAX_PATH]; static volatile LONG g_frames; static volatile int g_quiet;

/* ---- 窓 ---- */
static HWND(WINAPI *o_CWEA)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static HWND WINAPI h_CWEA(DWORD ex, LPCSTR cls, LPCSTR name, DWORD st, int x, int y, int w, int h, HWND par, HMENU m, HINSTANCE hi, LPVOID p)
{
    HWND r;
    if (HIWORD(cls) == 0 || strcmp(cls, "Sniper Elite")) return o_CWEA(ex, cls, name, st, x, y, w, h, par, m, hi, p);
    r = o_CWEA((ex | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW) & ~WS_EX_TOPMOST, cls, g_title, WS_POPUP, -6000, 0, 1024, 768, par, m, hi, p);
    ShowWindow(r, SW_SHOWNOACTIVATE);
    glog("window %s %dx%d st %x", name, w, h, st); g_hwnd = r; return r;
}
static int WINAPI h_MB(HWND w, LPCSTR t, LPCSTR c, UINT f) { glog("MessageBox [%s] %s", c ? c : "", t); return (f & 15) == MB_YESNO ? IDYES : IDOK; }

static BOOL WINAPI h_MW(HWND w, int x, int y, int cx, int cy, BOOL r) { glog("MoveWindow %d %d %d %d", x, y, cx, cy); return TRUE; }
/* 自分の音だけ消す */
#include <mmdeviceapi.h>
#include <audiopolicy.h>
static const GUID C_MMDE = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } }, I_MMDE = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } }, I_ASM = { 0xBFA971F1, 0x4D5E, 0x40BB, { 0x93, 0x5E, 0x96, 0x70, 0x39, 0xBF, 0xBE, 0xE4 } };
static DWORD WINAPI mute_th(LPVOID z)
{
    IMMDeviceEnumerator *e = 0; IMMDevice *d = 0; IAudioSessionManager *m = 0; ISimpleAudioVolume *v = 0; HRESULT r;
    CoInitializeEx(0, 0); r = CoCreateInstance(&C_MMDE, 0, 1, &I_MMDE, (void **)&e);
    if (r >= 0) r = IMMDeviceEnumerator_GetDefaultAudioEndpoint(e, 0, 0, &d); if (r >= 0) r = IMMDevice_Activate(d, &I_ASM, 1, 0, (void **)&m);
    if (r >= 0) r = IAudioSessionManager_GetSimpleAudioVolume(m, 0, 0, &v); if (r >= 0) r = ISimpleAudioVolume_SetMute(v, 1, 0); glog("mute %x", r);
    for (; v;) { Sleep(500); ISimpleAudioVolume_SetMute(v, 1, 0); } return 0;
}
/* ---- D3D8 ---- */
typedef struct { UINT w, h; int fmt; UINT n; int ms; int swap; HWND wnd; BOOL windowed; BOOL ads; int adf; DWORD fl; UINT hz; UINT iv; } PP8;
typedef struct { int fmt, type; DWORD usage; int pool; UINT size; int ms; UINT w, h; } SD8;
typedef struct { int pitch; void *bits; } LR8;
#define V(o, i) (((void ***)(o))[0][i])
static void do_shot(void *dev)
{
    void *bb = 0, *sy = 0; SD8 d; LR8 l; FILE *f; UINT y;
    if (((HRESULT(WINAPI *)(void *, UINT, int, void **))V(dev, 16))(dev, 0, 0, &bb) < 0) { glog("shot: bb"); return; }
    ((HRESULT(WINAPI *)(void *, SD8 *))V(bb, 8))(bb, &d);
    if (((HRESULT(WINAPI *)(void *, UINT, UINT, int, void **))V(dev, 27))(dev, d.w, d.h, d.fmt, &sy) >= 0) {
        HRESULT r = ((HRESULT(WINAPI *)(void *, void *, const RECT *, UINT, void *, const POINT *))V(dev, 28))(dev, bb, 0, 0, sy, 0);
        if (r >= 0 && ((HRESULT(WINAPI *)(void *, LR8 *, const RECT *, DWORD))V(sy, 9))(sy, &l, 0, 0x10) >= 0) {
            if ((f = fopen(g_name, "wb"))) {
                BITMAPFILEHEADER fh = { 0 }; BITMAPINFOHEADER ih = { sizeof ih };
                fh.bfType = 0x4d42; fh.bfOffBits = 54; fh.bfSize = 54 + d.w * d.h * 4; ih.biWidth = d.w; ih.biHeight = -(LONG)d.h; ih.biPlanes = 1; ih.biBitCount = 32;
                fwrite(&fh, 14, 1, f); fwrite(&ih, 40, 1, f); for (y = 0; y < d.h; y++) fwrite((char *)l.bits + y * l.pitch, 4, d.w, f); fclose(f);
            }
            ((HRESULT(WINAPI *)(void *))V(sy, 10))(sy);
        } else glog("shot: copy %x fmt %d", r, d.fmt);
        ((ULONG(WINAPI *)(void *))V(sy, 2))(sy);
    }
    ((ULONG(WINAPI *)(void *))V(bb, 2))(bb);
}
static HRESULT(WINAPI *o_Pres)(void *, const RECT *, const RECT *, HWND, const void *);
static HRESULT WINAPI h_Pres(void *d, const RECT *a, const RECT *b, HWND w, const void *r)
{
    InterlockedIncrement(&g_frames); if (g_shot) { do_shot(d); g_shot = 0; }
    return o_Pres(d, a, b, w, r);
}
static void fixpp(PP8 *p) { glog("PP %ux%u fmt %d n%u ms%d swap%d wnd%p win%d ads%d adf%d fl%x hz%u iv%x", p->w, p->h, p->fmt, p->n, p->ms, p->swap, p->wnd, p->windowed, p->ads, p->adf, p->fl, p->hz, p->iv); p->windowed = TRUE; p->hz = 0; p->iv = 0; p->fmt = 22; p->swap = 1; p->fl |= 0; if (!p->wnd) p->wnd = g_hwnd; }
static HRESULT(WINAPI *o_Reset)(void *, PP8 *);
static HRESULT WINAPI h_Reset(void *d, PP8 *p) { HRESULT r = 0; int i; for (i = 0; i < 100; i++) { fixpp(p); r = o_Reset(d, p); glog("Reset %x coop %x", r, ((HRESULT(WINAPI *)(void *))V(d, 3))(d)); if (r != 0x88760868) break; Sleep(100); } return r; }
static HRESULT(WINAPI *o_CD)(void *, UINT, int, HWND, DWORD, PP8 *, void **);
static HRESULT WINAPI h_CD(void *s, UINT ad, int t, HWND w, DWORD fl, PP8 *pp, void **dev)
{
    HRESULT r; int m[4] = { 0 }; ((HRESULT(WINAPI *)(void *, UINT, int *))V(s, 8))(s, ad, m); glog("mode %dx%d hz%d fmt%d type%d beh%x w%p", m[0], m[1], m[2], m[3], t, fl, w); fixpp(pp); r = o_CD(s, ad, t, w, fl, pp, dev); glog("CreateDevice %x", r);
    if (r >= 0 && !o_Pres) { MH_CreateHook(V(*dev, 15), h_Pres, (void **)&o_Pres); MH_CreateHook(V(*dev, 14), h_Reset, (void **)&o_Reset); MH_EnableHook(MH_ALL_HOOKS); }
    return r;
}
static void *(WINAPI *o_D8)(UINT);
static void *WINAPI h_D8(UINT v) { void *d = o_D8(v); if (d && !o_CD) { MH_CreateHook(V(d, 15), h_CD, (void **)&o_CD); MH_EnableHook(MH_ALL_HOOKS); } glog("D3D8 %p", d); return d; }

/* ---- 入力 ---- */
static volatile int g_k[256], g_mb[3]; static volatile LONG g_rx, g_ry, g_rz; typedef struct { DWORD o, d; } Ev; static Ev g_kq[256], g_mq[256]; static volatile LONG g_kn, g_mn;
static void qp(Ev *q, volatile LONG *n, DWORD o, DWORD d) { EnterCriticalSection(&g_cs); if (*n < 256) { q[*n].o = o; q[*n].d = d; (*n)++; } LeaveCriticalSection(&g_cs); }
static IDirectInputDevice8A *g_kbd, *g_mouse;
static HRESULT(WINAPI *o_GDS)(IDirectInputDevice8A *, DWORD, LPVOID); static HRESULT(WINAPI *o_GDD)(IDirectInputDevice8A *, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
static HRESULT(WINAPI *o_SCL)(IDirectInputDevice8A *, HWND, DWORD); static HRESULT(WINAPI *o_ACQ)(IDirectInputDevice8A *);
static HRESULT WINAPI h_GDS(IDirectInputDevice8A *d, DWORD n, LPVOID p)
{
    memset(p, 0, n);
    if (n == 256) { int i; for (i = 0; i < 256; i++) if (g_k[i]) ((uint8_t *)p)[i] = 0x80; }
    else if (n == sizeof(DIMOUSESTATE) || n == sizeof(DIMOUSESTATE2)) { DIMOUSESTATE *m = p; m->lX = InterlockedExchange(&g_rx, 0); m->lY = InterlockedExchange(&g_ry, 0); m->lZ = InterlockedExchange(&g_rz, 0); if (g_mb[0]) m->rgbButtons[0] = 0x80; if (g_mb[1]) m->rgbButtons[1] = 0x80; }
    return DI_OK;
}
static HRESULT WINAPI h_GDD(IDirectInputDevice8A *d, DWORD sz, LPDIDEVICEOBJECTDATA od, LPDWORD in, DWORD fl)
{
    Ev *q = d == g_kbd ? g_kq : g_mq; volatile LONG *n = d == g_kbd ? &g_kn : &g_mn; DWORD cap = in ? *in : 0, i = 0;
    EnterCriticalSection(&g_cs);
    if (od) for (; i < cap && (LONG)i < *n; i++) { DIDEVICEOBJECTDATA *e = (void *)((char *)od + i * sz); memset(e, 0, sz); e->dwOfs = q[i].o; e->dwData = q[i].d; e->dwTimeStamp = GetTickCount(); }
    if (!(fl & DIGDD_PEEK)) { if (!od) *n = 0; else { memmove(q, q + i, (*n - i) * sizeof *q); *n -= i; } }
    if (in) *in = i;
    LeaveCriticalSection(&g_cs); return DI_OK;
}
static HRESULT WINAPI h_SCL(IDirectInputDevice8A *d, HWND w, DWORD f) { o_SCL(d, w, DISCL_BACKGROUND | DISCL_NONEXCLUSIVE); return DI_OK; }
static HRESULT WINAPI h_ACQ(IDirectInputDevice8A *d) { return DI_OK; }
static HRESULT(WINAPI *o_DICD)(IDirectInput8A *, REFGUID, LPDIRECTINPUTDEVICE8A *, LPUNKNOWN);
static HRESULT WINAPI h_DICD(IDirectInput8A *s, REFGUID g, LPDIRECTINPUTDEVICE8A *dev, LPUNKNOWN u)
{
    HRESULT r = o_DICD(s, g, dev, u);
    if (r >= 0 && dev && *dev) {
        if (IsEqualGUID(g, &GUID_SysKeyboard)) g_kbd = *dev; if (IsEqualGUID(g, &GUID_SysMouse)) g_mouse = *dev;
        glog("DI device kbd %d mouse %d", g_kbd == *dev, g_mouse == *dev);
        if (!o_GDS) { MH_CreateHook(V(*dev, 13), h_SCL, (void **)&o_SCL); MH_CreateHook(V(*dev, 7), h_ACQ, (void **)&o_ACQ); MH_CreateHook(V(*dev, 9), h_GDS, (void **)&o_GDS); MH_CreateHook(V(*dev, 10), h_GDD, (void **)&o_GDD); MH_EnableHook(MH_ALL_HOOKS); }
    }
    return r;
}
static HRESULT(WINAPI *o_DI8)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
static HRESULT WINAPI h_DI8(HINSTANCE h, DWORD v, REFIID id, LPVOID *out, LPUNKNOWN u) { HRESULT r = o_DI8(h, v, id, out, u); if (r >= 0 && !o_DICD) { MH_CreateHook(V(*out, 3), h_DICD, (void **)&o_DICD); MH_EnableHook(MH_ALL_HOOKS); } return r; }
/* 通信の待ち受けは自分の機械の中だけにする（ファイアウォールの確認窓を出さない） */
static int(WINAPI *o_bind)(SOCKET, const struct sockaddr *, int);
static int WINAPI h_bind(SOCKET s, const struct sockaddr *a, int n) { struct sockaddr_in b; if (a && n >= sizeof b && a->sa_family == AF_INET) { memcpy(&b, a, sizeof b); b.sin_addr.s_addr = 0x0100007f; return o_bind(s, (struct sockaddr *)&b, n); } return o_bind(s, a, n); }

/* ---- 描いた文字の記録（固定の番地はテスト版だけ） ---- */
static int(__cdecl *o_draw)(int, int, int, int, int, int, int, int, int, int, int, int);
static int __cdecl h_draw(const wchar_t *s, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l)
{
    static uint32_t seen[65536]; uint32_t v = 2166136261u; const wchar_t *p; int a[8], q;
    if (s && g_want[0] && wcsstr(s, g_want)) g_hit = 1;
    if (s && !g_quiet) {
        for (p = s; *p; p++) v = (v ^ *p) * 16777619u; v ^= b * 31 ^ d * 7;
        if (seen[v & 65535] != v) {
            seen[v & 65535] = v; for (p = s, q = 0; *p; p++) q += *p >= 0x3041 && *p < 0xa000; if (q > 5) g_new = 1; EnterCriticalSection(&g_cs);
            if (!g_drawn) { char z[MAX_PATH]; sprintf(z, "%sdrawn.txt", g_dir); g_drawn = fopen(z, "wb"); }
            if (g_drawn) {
                a[0] = b; a[1] = c; a[2] = d; a[3] = e; a[4] = f; a[5] = g; a[6] = h; a[7] = i;
                for (q = 0; q < 8; q++) { float t = *(float *)&a[q]; if (a[q] == 0 || (t > -20000 && t < 20000 && (t > .0001f || t < -.0001f))) fprintf(g_drawn, "%.3f ", t); else fprintf(g_drawn, "x%x ", a[q]); }
                fputc('\t', g_drawn);
                for (p = s; *p; p++) { char u[8]; int n; if (*p == 10) { fputs("\\n", g_drawn); continue; } if (*p >= 0xe000 && *p < 0xf900) { fprintf(g_drawn, "<%04x>", *p); continue; } n = WideCharToMultiByte(CP_UTF8, 0, p, 1, u, 8, 0, 0); fwrite(u, 1, n, g_drawn); }
                fputc(10, g_drawn); fflush(g_drawn);
            }
            LeaveCriticalSection(&g_cs);
        }
    }
    return o_draw((int)s, b, c, d, e, f, g, h, i, j, k, l);
}
/* ---- 命令 ---- */
static int dik(const char *n)
{
    static const struct { const char *n; int k; } T[] = { { "ret", 0x1c }, { "esc", 1 }, { "up", 0xc8 }, { "down", 0xd0 }, { "left", 0xcb }, { "right", 0xcd }, { "space", 0x39 }, { "tab", 0xf }, { "bs", 0xe }, { "lctrl", 0x1d }, { "lshift", 0x2a }, { "del", 0xd3 } };
    static const char *row = "1234567890-=\0\0qwertyuiop[]\0\0asdfghjkl;'`\0\\zxcvbnm,./"; int i;
    for (i = 0; i < 12; i++) if (!strcmp(T[i].n, n)) return T[i].k;
    if (n[0] == 'f' && n[1]) return 0x3a + atoi(n + 1);
    if (!n[1]) for (i = 0; i < 52; i++) if (row[i] == n[0]) return i + 2;
    return (int)strtol(n, 0, 16);
}
static void vkey(int k, int dn) { UINT vk = MapVirtualKeyA(k & 0x7f, 3); if (k & 0x80) { if (k == 0xc8) vk = VK_UP; if (k == 0xd0) vk = VK_DOWN; if (k == 0xcb) vk = VK_LEFT; if (k == 0xcd) vk = VK_RIGHT; if (k == 0xd3) vk = VK_DELETE; } g_k[k] = dn; qp(g_kq, &g_kn, k, dn ? 0x80 : 0); PostMessageA(g_hwnd, dn ? WM_KEYDOWN : WM_KEYUP, vk, 1 | (k & 0x7f) << 16 | (k & 0x80 ? 1 << 24 : 0) | (dn ? 0 : 0xC0000000)); }
static void mbtn(int b, int dn) { g_mb[b] = dn; qp(g_mq, &g_mn, DIMOFS_BUTTON0 + b, dn ? 0x80 : 0); PostMessageA(g_hwnd, b ? (dn ? WM_RBUTTONDOWN : WM_RBUTTONUP) : (dn ? WM_LBUTTONDOWN : WM_LBUTTONUP), 0, 0); }
static DWORD WINAPI th(LPVOID z)
{
    char p[MAX_PATH], d[MAX_PATH]; static char l[600]; sprintf(p, "%scmd.txt", g_dir); sprintf(d, "%scmd.done", g_dir);
    for (;;) {
        FILE *f; Sleep(15); if (GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES || !(f = fopen(p, "r"))) continue;
        while (fgets(l, sizeof l, f)) {
            char c[32] = "", a[300] = ""; int x, y = 0, i; sscanf(l, "%31s %299s %d", c, a, &y); x = atoi(a);
            if (!strcmp(c, "shot")) { sprintf(g_name, "%s%s.bmp", g_dir, a); g_shot = 1; for (i = 0; i < 500 && g_shot; i++) Sleep(10); }
            else if (!strcmp(c, "key")) { int k = dik(a); vkey(k, 1); Sleep(y ? y : 90); vkey(k, 0); Sleep(90); }
            else if (!strcmp(c, "down")) vkey(dik(a), 1);
            else if (!strcmp(c, "up")) vkey(dik(a), 0);
            else if (!strcmp(c, "type")) { for (i = 0; a[i]; i++) { int k = dik((char[2]){ a[i], 0 }); vkey(k, 1); PostMessageA(g_hwnd, WM_CHAR, a[i], 1); Sleep(60); vkey(k, 0); Sleep(60); } }
            else if (!strcmp(c, "click")) { mbtn(x, 1); Sleep(y ? y : 100); mbtn(x, 0); Sleep(80); }
            else if (!strcmp(c, "mdown")) mbtn(x, 1);
            else if (!strcmp(c, "mup")) mbtn(x, 0);
            else if (!strcmp(c, "mrel")) { g_rx += x; g_ry += y; qp(g_mq, &g_mn, DIMOFS_X, x); qp(g_mq, &g_mn, DIMOFS_Y, y); Sleep(50); }
            else if (!strcmp(c, "active")) { PostMessageA(g_hwnd, WM_ACTIVATEAPP, 1, 0); PostMessageA(g_hwnd, WM_ACTIVATE, 1, 0); PostMessageA(g_hwnd, WM_SETFOCUS, 0, 0); }
            else if (!strcmp(c, "wait")) Sleep(x);
            else if (!strcmp(c, "peek")) { uint32_t v = strtoul(a, 0, 16); for (i = 0; i <= y; i++) glog("peek %x = %x %f", v + i * 4, IsBadReadPtr((void *)(v + i * 4), 4) ? 0 : *(uint32_t *)(v + i * 4), IsBadReadPtr((void *)(v + i * 4), 4) ? 0 : *(float *)(v + i * 4)); }
            else if (!strcmp(c, "poke")) { uint32_t v = strtoul(a, 0, 16); if (!IsBadWritePtr((void *)v, 4)) *(uint32_t *)v = y; }
            else if (!strcmp(c, "goto")) { extern volatile int g_goto; g_goto = x; }
            else if (!strcmp(c, "level")) { if (a[0] == '-') g_level[0] = 0; else sprintf(g_level, "level%.3s", a); }
            else if (!strcmp(c, "until") || !strcmp(c, "press")) {   /* 文字が描かれるまで待つ／押し続ける */
                char *q = strrchr(l, ' ') + 1; int t0 = GetTickCount(), lim = c[0] == 'p' ? 25000 : 6000, k = c[0] == 'p' ? dik(a) : 0, tk = 0;
                q[strcspn(q, "\r\n")] = 0; g_hit = 0; MultiByteToWideChar(CP_UTF8, 0, q, -1, g_want, 60);
                while (!g_hit && (int)GetTickCount() - t0 < lim) { if (k && (int)GetTickCount() - tk > 900) { vkey(k, 1); Sleep(80); vkey(k, 0); tk = GetTickCount(); } Sleep(20); }
                glog("%s %s %d %d", c, q, g_hit, (int)GetTickCount() - t0); g_want[0] = 0; if (!g_hit) { glog("待ち切れない: %s", q); break; } Sleep(350);
            }
            else if (!strcmp(c, "auto")) {   /* 新しい日本語が出るたびに撮る: auto 接頭辞 ミリ秒 */
                static int no; int t0 = GetTickCount();
                while ((int)GetTickCount() - t0 < y && no < 60) { if (g_new) { Sleep(260); g_new = 0; sprintf(g_name, "%s%s%02d.bmp", g_dir, a, no++); g_shot = 1; for (i = 0; i < 300 && g_shot; i++) Sleep(10); } Sleep(20); }
            }
            else if (!strcmp(c, "copy")) { uint32_t v1 = 0, v2 = 0; sscanf(l, "copy %x %x", &v1, &v2); if (!IsBadReadPtr((void *)v1, 40) && !IsBadWritePtr((void *)v2, 40)) memcpy((void *)v2, (void *)v1, 40); }
            else if (!strcmp(c, "note")) glog("note %s", l);
        }
        fclose(f); remove(p); f = fopen(d, "w"); if (f) { fprintf(f, "%ld", g_frames); fclose(f); }
    }
}
static LONG WINAPI veh(EXCEPTION_POINTERS *x)
{
    static int n; uint32_t *sp = (uint32_t *)x->ContextRecord->Esp; int i, k = 0; char u[600]; if (x->ExceptionRecord->ExceptionCode != 0xc0000005 || n++ > 5) return 0; u[0] = 0;
    for (i = 0; i < 300 && k < 500; i++) if (!IsBadReadPtr(sp + i, 4) && sp[i] > 0x401000 && sp[i] < 0x6e7000) k += sprintf(u + k, "%x ", sp[i]);
    glog("AV eip %x addr %x | %s", x->ContextRecord->Eip, x->ExceptionRecord->ExceptionInformation[1], u); return 0;
}
void test_init(void)
{
    HMODULE e = GetModuleHandleA(0); InitializeCriticalSection(&g_cs); g_en = GetEnvironmentVariableA("SEJP_EN", 0, 0) != 0; sprintf(g_title, "SEJP-TEST %lu", GetCurrentProcessId());
    AddVectoredExceptionHandler(1, veh); MH_Initialize();
    iat_hook(e, "USER32.dll", "CreateWindowExA", h_CWEA, (void **)&o_CWEA); { void *o; iat_hook(e, "USER32.dll", "MessageBoxA", h_MB, &o); iat_hook(e, "USER32.dll", "MoveWindow", h_MW, &o); }
    CreateThread(0, 0, mute_th, 0, 0, 0);
    iat_hook(e, "d3d8.dll", "Direct3DCreate8", h_D8, (void **)&o_D8); iat_hook(e, "DINPUT8.dll", "DirectInput8Create", h_DI8, (void **)&o_DI8);
    { void *b = GetProcAddress(LoadLibraryA("ws2_32.dll"), "bind"); if (b) MH_CreateHook(b, h_bind, (void **)&o_bind); }
    if (*(uint32_t *)0x40f570 == 0xa058ec83) MH_CreateHook((void *)0x40f570, h_draw, (void **)&o_draw); else glog("draw 番地違い");
    MH_EnableHook(MH_ALL_HOOKS); CreateThread(0, 0, th, 0, 0, 0); glog("start en %d", g_en);
}
#endif
