/* 試験用（配布版には入らない）。固有タイトル「SEV2JP-TEST pid」の画面外の窓で動かし、_jp\test\cmd.txt の命令を実行する。
 *  key NAME [ms] / wait ms / move X Y / click X Y / look DX DY / btn L|R ms / shot FILE / quit */
#ifdef SEJP_TEST
#define COBJMACROS
#include "sejp.h"
#include <stdarg.h>
#include <d3d11.h>
#include <dxgi.h>
#define DIRECTINPUT_VERSION 0x800
#include <dinput.h>
#include <shlobj.h>
#include "minhook/include/MinHook.h"
static DWORD g_b0; /* 読み込み位置 - 0x400000 */
#define INX(v) ((v) - g_b0 > 0x401000 && (v) - g_b0 < 0x831000)
static char g_t[MAX_PATH]; static CRITICAL_SECTION g_lcs; static HWND g_hwnd; static char g_title[64];
void glog(const char *fmt, ...)
{
    char b[1500]; va_list a; HANDLE h; DWORD n; char p[MAX_PATH]; int k;
    if (!g_t[0]) return;
    va_start(a, fmt); k = _vsnprintf(b, 1490, fmt, a); va_end(a); if (k < 0) k = 1490;
    b[k++] = '\r'; b[k++] = '\n';
    EnterCriticalSection(&g_lcs);
    sprintf(p, "%slog.txt", g_t);
    { static HANDLE lh = 0; WCHAR w[MAX_PATH]; if (!lh) { MultiByteToWideChar(0, 0, p, -1, w, MAX_PATH); lh = CreateFileW(w, FILE_APPEND_DATA, 7, 0, OPEN_ALWAYS, 0, 0); } h = lh; }
    WriteFile(h, b, k, &n, 0);
    LeaveCriticalSection(&g_lcs);
}
static int g_mx = 640, g_my = 360, g_dx, g_dy; static BYTE g_btn[8], g_key[256];
typedef struct { DWORD due; int type, a, b; } Ev; static Ev g_q[1024]; static int g_h, g_e;
static void push(DWORD due, int t, int a, int b) { Ev *e = &g_q[g_e & 1023]; e->due = due; e->type = t; e->a = a; e->b = b; g_e++; }
static const struct { const char *n; int dik, vk; } K[] = {{"return",0x1c,13},{"escape",1,27},{"space",0x39,32},{"up",0xc8,38},{"down",0xd0,40},{"left",0xcb,37},{"right",0xcd,39},{"tab",0xf,9},
 {"w",0x11,'W'},{"a",0x1e,'A'},{"s",0x1f,'S'},{"d",0x20,'D'},{"e",0x12,'E'},{"q",0x10,'Q'},{"r",0x13,'R'},{"f",0x21,'F'},{"c",0x2e,'C'},{"x",0x2d,'X'},{"v",0x2f,'V'},{"b",0x30,'B'},{"g",0x22,'G'},{"m",0x32,'M'},{"o",0x18,'O'},{"i",0x17,'I'},{"j",0x24,'J'},{"t",0x14,'T'},{"y",0x15,'Y'},{"z",0x2c,'Z'},{"n",0x31,'N'},{"h",0x23,'H'},{"l",0x26,'L'},{"k",0x25,'K'},{"u",0x16,'U'},{"p",0x19,'P'},
 {"1",2,'1'},{"2",3,'2'},{"3",4,'3'},{"4",5,'4'},{"5",6,'5'},{"6",7,'6'},{"7",8,'7'},{"8",9,'8'},{"shift",0x2a,16},{"ctrl",0x1d,17},{"alt",0x38,18},{"back",0xe,8},{"f1",0x3b,0x70},{"pgdn",0xd1,0x22},{"pgup",0xc9,0x21},{0}};
static char g_shot[MAX_PATH]; static BYTE g_vk[256]; static DWORD WINAPI watch_th(LPVOID);
static void pump(void)
{
    static DWORD last, tail; char p[MAX_PATH]; DWORD now = GetTickCount(), n = 0, due; static char all[8192]; WCHAR w[MAX_PATH]; HANDLE h; char *s;
    EnterCriticalSection(&g_lcs);
    while (g_h != g_e && (int)(now - g_q[g_h & 1023].due) >= 0) {
        Ev *e = &g_q[g_h++ & 1023];
        if (e->type == 0) { g_key[K[e->a].dik] = e->b ? 0x80 : 0; g_vk[K[e->a].vk] = e->b ? 0x80 : 0; if (g_hwnd) { PostMessageA(g_hwnd, e->b ? WM_KEYDOWN : WM_KEYUP, K[e->a].vk, 1 | K[e->a].dik << 16 | (e->b ? 0 : 0xc0000000)); } }
        if (e->type == 1) { g_mx = e->a; g_my = e->b; if (g_hwnd) PostMessageA(g_hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(g_mx, g_my)); }
        if (e->type == 2) { g_btn[e->a] = e->b ? 0x80 : 0; g_vk[e->a ? 2 : 1] = g_btn[e->a]; if (g_hwnd) PostMessageA(g_hwnd, e->a ? (e->b ? WM_RBUTTONDOWN : WM_RBUTTONUP) : (e->b ? WM_LBUTTONDOWN : WM_LBUTTONUP), 0, MAKELPARAM(g_mx, g_my)); }
        if (e->type == 3) { g_dx += e->a; g_dy += e->b; }
        if (e->type == 4) sprintf(g_shot, "%s%d.raw", g_t, e->a);
    }
    if (now - last > 40) {
        last = now; sprintf(p, "%scmd.txt", g_t); MultiByteToWideChar(0, 0, p, -1, w, MAX_PATH);
        h = CreateFileW(w, GENERIC_READ | DELETE, 0, 0, OPEN_EXISTING, FILE_FLAG_DELETE_ON_CLOSE, 0);
        if (h != INVALID_HANDLE_VALUE) {
            ReadFile(h, all, sizeof all - 1, &n, 0); all[n] = 0; CloseHandle(h);
            due = (int)(tail - now) > 0 ? tail : now;
            for (s = strtok(all, "\r\n"); s; s = strtok(0, "\r\n")) {
                char c[32] = "", k[32] = ""; int x = 0, y = 0, i;
                sscanf(s, "%31s", c);
                if (!strcmp(c, "key")) { x = 90; sscanf(s, "%*s %31s %d", k, &x); for (i = 0; K[i].n; i++) if (!strcmp(K[i].n, k)) { push(due, 0, i, 1); due += x; push(due, 0, i, 0); due += 120; } }
                else if (!strcmp(c, "down") || !strcmp(c, "up")) { sscanf(s, "%*s %31s", k); for (i = 0; K[i].n; i++) if (!strcmp(K[i].n, k)) push(due, 0, i, c[0] == 'd'); }
                else if (!strcmp(c, "wait")) { sscanf(s, "%*s %d", &x); due += x; }
                else if (!strcmp(c, "move") || !strcmp(c, "click")) { sscanf(s, "%*s %d %d", &x, &y); push(due, 1, x - 1, y); due += 60; push(due, 1, x, y); due += 150; if (c[0] == 'c') { push(due, 2, 0, 1); due += 100; push(due, 2, 0, 0); due += 100; } }
                else if (!strcmp(c, "btn")) { x = 100; sscanf(s, "%*s %31s %d", k, &x); push(due, 2, k[0] == 'R', 1); due += x; push(due, 2, k[0] == 'R', 0); due += 80; }
                else if (!strcmp(c, "look")) { sscanf(s, "%*s %d %d", &x, &y); push(due, 3, x, y); due += 60; }
                else if (!strcmp(c, "shot")) { sscanf(s, "%*s %d", &x); push(due, 4, x, 0); due += 100; }
                else if (!strcmp(c, "watch")) { static WCHAR w[32]; int o = 0; char *t = s + 5; while (*t && o < 30) { w[o++] = (WCHAR)strtoul(t, &t, 16); while (*t == ' ') t++; } w[o] = 0; CloseHandle(CreateThread(0, 0, watch_th, w, 0, 0)); }
                else if (!strcmp(c, "quit")) TerminateProcess(GetCurrentProcess(), 0);
            }
            tail = due;
        }
    }
    LeaveCriticalSection(&g_lcs);
}
/* ---- 読み取りの監視（watch 16進の字 …） ---- */
#include <tlhelp32.h>
static DWORD g_wa[4]; static struct { DWORD ip, n, st[10]; } g_hit[256]; static int g_nhit;
static void setdr(void)
{
    HANDLE t = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); THREADENTRY32 e; e.dwSize = sizeof e;
    if (Thread32First(t, &e)) do {
        HANDLE h; CONTEXT c; int i; if (e.th32OwnerProcessID != GetCurrentProcessId() || e.th32ThreadID == GetCurrentThreadId()) continue;
        h = OpenThread(THREAD_ALL_ACCESS, 0, e.th32ThreadID); if (!h) continue;
        SuspendThread(h); memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_DEBUG_REGISTERS; GetThreadContext(h, &c);
        c.Dr0 = g_wa[0]; c.Dr1 = g_wa[1]; c.Dr2 = g_wa[2]; c.Dr3 = g_wa[3]; c.Dr7 = 0;
        for (i = 0; i < 4; i++) if (g_wa[i]) c.Dr7 |= 1 << (i * 2) | 7 << (16 + i * 4);
        c.Dr6 = 0; SetThreadContext(h, &c); ResumeThread(h); CloseHandle(h);
    } while (Thread32Next(t, &e));
    CloseHandle(t);
}
static DWORD WINAPI watch_th(LPVOID x)
{
    WCHAR *pat = (WCHAR *)x; int n = (int)wcslen(pat) * 2, k = 0, i, j; MEMORY_BASIC_INFORMATION m; BYTE *p = 0;
    memset(g_wa, 0, sizeof g_wa); g_nhit = 0;
    while (VirtualQuery(p, &m, sizeof m) && k < 4) {
        if (m.State == MEM_COMMIT && (m.Protect & 0xff) == PAGE_READWRITE && !(m.Protect & PAGE_GUARD) && m.RegionSize < 0x10000000) {
            BYTE *q = (BYTE *)m.BaseAddress, *e = q + m.RegionSize - n;
            __try { for (; q < e && k < 4; q += 2) if (*(WCHAR *)q == *pat && q != (BYTE *)pat && !memcmp(q, pat, n)) { glog("watch hit %p", q); g_wa[k++] = (DWORD)(q + 4); } } __except (1) {}
        }
        p = (BYTE *)m.BaseAddress + m.RegionSize;
    }
    setdr(); Sleep(4000); memset(g_wa, 0, sizeof g_wa); setdr();
    for (i = 0; i < g_nhit; i++) { char b[300]; b[0] = 0; for (j = 0; j < 10; j++) sprintf(b + strlen(b), " %x", g_hit[i].st[j]); glog("read ip=%x n=%u st=%s", g_hit[i].ip - g_b0, g_hit[i].n, b); }
    glog("watch end"); return 0;
}
/* ---- 画面 ---- */
static HRESULT(STDMETHODCALLTYPE *o_Present)(IDXGISwapChain *, UINT, UINT);
static HRESULT(STDMETHODCALLTYPE *o_SetFS)(IDXGISwapChain *, BOOL, IDXGIOutput *);
static HRESULT(STDMETHODCALLTYPE *o_CSC)(IDXGIFactory *, IUnknown *, DXGI_SWAP_CHAIN_DESC *, IDXGISwapChain **);
static void grab(IDXGISwapChain *sc)
{
    ID3D11Texture2D *bb = 0, *st = 0, *rs = 0; ID3D11Device *dv = 0; ID3D11DeviceContext *cx = 0; D3D11_TEXTURE2D_DESC d; D3D11_MAPPED_SUBRESOURCE m; UINT y;
    if (FAILED(IDXGISwapChain_GetBuffer(sc, 0, &IID_ID3D11Texture2D, (void **)&bb))) return;
    ID3D11Texture2D_GetDevice(bb, &dv); ID3D11Device_GetImmediateContext(dv, &cx); ID3D11Texture2D_GetDesc(bb, &d);
    if (d.SampleDesc.Count > 1) { d.SampleDesc.Count = 1; d.SampleDesc.Quality = 0; d.BindFlags = 0; d.Usage = 0; d.MiscFlags = 0; if (SUCCEEDED(ID3D11Device_CreateTexture2D(dv, &d, 0, &rs))) ID3D11DeviceContext_ResolveSubresource(cx, (ID3D11Resource *)rs, 0, (ID3D11Resource *)bb, 0, d.Format); }
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; d.MiscFlags = 0;
    if (SUCCEEDED(ID3D11Device_CreateTexture2D(dv, &d, 0, &st))) {
        ID3D11DeviceContext_CopyResource(cx, (ID3D11Resource *)st, (ID3D11Resource *)(rs ? rs : bb));
        if (SUCCEEDED(ID3D11DeviceContext_Map(cx, (ID3D11Resource *)st, 0, D3D11_MAP_READ, 0, &m))) {
            WCHAR w[MAX_PATH], w2[MAX_PATH]; HANDLE f; DWORD n, hd[3]; hd[0] = d.Width; hd[1] = d.Height; hd[2] = d.Format;
            MultiByteToWideChar(0, 0, g_shot, -1, w2, MAX_PATH); wsprintfW(w, L"%s.tmp", w2);
            f = CreateFileW(w, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); WriteFile(f, hd, 12, &n, 0);
            for (y = 0; y < d.Height; y++) WriteFile(f, (char *)m.pData + y * m.RowPitch, d.Width * 4, &n, 0);
            CloseHandle(f); MoveFileExW(w, w2, 1); ID3D11DeviceContext_Unmap(cx, (ID3D11Resource *)st, 0);
        }
        ID3D11Texture2D_Release(st);
    }
    if (rs) ID3D11Texture2D_Release(rs);
    ID3D11DeviceContext_Release(cx); ID3D11Device_Release(dv); ID3D11Texture2D_Release(bb);
}
static HRESULT STDMETHODCALLTYPE h_Present(IDXGISwapChain *s, UINT a, UINT b)
{
    static int once; if (!once) { once = 1; glog("present"); }
    pump(); if (g_shot[0]) { grab(s); g_shot[0] = 0; }
    return o_Present(s, 1, b);
}
static HRESULT STDMETHODCALLTYPE h_SetFS(IDXGISwapChain *s, BOOL f, IDXGIOutput *o) { return S_OK; }
static HRESULT STDMETHODCALLTYPE h_CSC(IDXGIFactory *f, IUnknown *d, DXGI_SWAP_CHAIN_DESC *ds, IDXGISwapChain **o)
{
    HRESULT r; ds->Windowed = TRUE; r = o_CSC(f, d, ds, o); glog("SwapChain %x %ux%u", r, ds->BufferDesc.Width, ds->BufferDesc.Height); return r;
}
static DWORD WINAPI th(LPVOID x)
{
    HWND w; DXGI_SWAP_CHAIN_DESC d; IDXGISwapChain *sc = 0; ID3D11Device *dv = 0; HRESULT r; IDXGIFactory *f = 0;
    CreateDXGIFactory(&IID_IDXGIFactory, (void **)&f);
    if (f) { MH_CreateHook((*(void ***)f)[10], h_CSC, (void **)&o_CSC); MH_EnableHook((*(void ***)f)[10]); }
    w = CreateWindowW(L"STATIC", L"sejp dummy", WS_POPUP, 0, 0, 16, 16, 0, 0, 0, 0); memset(&d, 0, sizeof d);
    d.BufferCount = 1; d.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.BufferDesc.Width = d.BufferDesc.Height = 16; d.BufferUsage = 0x20; d.OutputWindow = w; d.SampleDesc.Count = 1; d.Windowed = 1;
    r = D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, 0, 0, D3D11_SDK_VERSION, &d, &sc, &dv, 0, 0);
    glog("dummy %x", r); if (FAILED(r)) return 0;
    MH_CreateHook((*(void ***)sc)[8], h_Present, (void **)&o_Present); MH_CreateHook((*(void ***)sc)[10], h_SetFS, (void **)&o_SetFS);
    MH_EnableHook(MH_ALL_HOOKS);
    return 0;
}
/* ---- 窓と入力 ---- */
#define UH(n, ret, args) static ret(WINAPI *o_##n) args; static ret WINAPI h_##n args
UH(CreateWindowExA, HWND, (DWORD ex, LPCSTR c, LPCSTR t, DWORD st, int x, int y, int w, int h, HWND p, HMENU m, HINSTANCE i, LPVOID l))
{
    HWND r;
    if (((ULONG_PTR)c >> 16) && !strcmp(c, "SniperV2")) {
        r = o_CreateWindowExA(ex | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, c, g_title, (st & ~(WS_VISIBLE | WS_MAXIMIZE)) , -4000, 100, w, h, p, m, i, l);
        g_hwnd = r; glog("window %p %dx%d st=%x", r, w, h, st); o_CreateWindowExA = o_CreateWindowExA; ShowWindow(r, SW_SHOWNOACTIVATE); return r;
    }
    return o_CreateWindowExA(ex, c, t, st, x, y, w, h, p, m, i, l);
}
UH(SetWindowTextA, BOOL, (HWND h, LPCSTR t)) { return o_SetWindowTextA(h, h == g_hwnd ? g_title : t); }
UH(ShowWindow, BOOL, (HWND h, int c)) { return o_ShowWindow(h, h == g_hwnd && c ? SW_SHOWNOACTIVATE : c); }
UH(SetForegroundWindow, BOOL, (HWND h)) { return TRUE; }
UH(GetForegroundWindow, HWND, (void)) { return g_hwnd ? g_hwnd : o_GetForegroundWindow(); }
UH(SetWindowPos, BOOL, (HWND h, HWND a, int x, int y, int cx, int cy, UINT f)) { if (h == g_hwnd) { x = -4000; y = 100; f |= SWP_NOACTIVATE | SWP_NOZORDER; a = 0; } return o_SetWindowPos(h, a, x, y, cx, cy, f); }
UH(MoveWindow, BOOL, (HWND h, int x, int y, int cx, int cy, BOOL b)) { if (h == g_hwnd) { x = -4000; y = 100; } return o_MoveWindow(h, x, y, cx, cy, b); }
UH(SetCursorPos, BOOL, (int x, int y)) { return TRUE; }
UH(ClipCursor, BOOL, (const RECT *r)) { return TRUE; }
UH(GetCursorPos, BOOL, (LPPOINT p)) { if (!g_hwnd) return o_GetCursorPos(p); p->x = g_mx; p->y = g_my; ClientToScreen(g_hwnd, p); return TRUE; }
UH(GetAsyncKeyState, SHORT, (int v)) { return g_vk[v & 255] ? (SHORT)0x8001 : 0; }
static HANDLE (WINAPI *o_CMA)(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR);
static HANDLE WINAPI h_CMA(LPSECURITY_ATTRIBUTES a, BOOL b, LPCSTR n) { char t[64]; if (n && !strcmp(n, "SniperV2")) { sprintf(t, "SniperV2_t%lu", GetCurrentProcessId()); n = t; } return o_CMA(a, b, n); }
/* SEJP_MAP=BodeMuseum/M05_BodeMuseum : 最初のステージの読み込みを別のステージに差し替える */
int test_map(const char *n, char *out)
{
    static char m[128]; static int st; char *s;
    if (!st) { st = 1; if (!GetEnvironmentVariableA("SEJP_MAP", m, 128)) m[0] = 0; }
    if (!m[0] || _strnicmp(n, "envs/Tutorial/", 14)) return 0;
    s = strchr(m, '/');
    if (!_strnicmp(n + 14, "M01_Tutorial", 12)) sprintf(out, "envs/%s%s", m, n + 26);
    else if (!_strnicmp(n + 14, "Tutorial", 8)) sprintf(out, "envs/%.*s/%.*s%s", (int)(s - m), m, (int)(s - m), m, n + 22);
    else return 0;
    return 1;
}
UH(GetSystemMetrics, int, (int i)) { return i == 0 ? 1280 : i == 1 ? 720 : o_GetSystemMetrics(i); }
UH(GetKeyState, SHORT, (int v)) { return g_vk[v & 255] ? (SHORT)0x8001 : 0; }
UH(SHGetFolderPathA, HRESULT, (HWND h, int c, HANDLE t, DWORD f, LPSTR p)) { sprintf(p, "%shome", g_t); glog("folder %x", c); return S_OK; }
static HRESULT WINAPI h_Sub(HWND h, int c, HANDLE t, DWORD f, LPCSTR s, LPSTR p) { sprintf(p, "%shome\\%s", g_t, s); SHCreateDirectoryExA(0, p, 0); glog("folder %x %s", c, s); return S_OK; }
static HRESULT(STDMETHODCALLTYPE *o_GDS)(IDirectInputDevice8A *, DWORD, LPVOID);
static HRESULT(STDMETHODCALLTYPE *o_GDD)(IDirectInputDevice8A *, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
static HRESULT(STDMETHODCALLTYPE *o_Acq)(IDirectInputDevice8A *);
static HRESULT(STDMETHODCALLTYPE *o_Coop)(IDirectInputDevice8A *, HWND, DWORD);
static HRESULT(STDMETHODCALLTYPE *o_CD)(IDirectInput8A *, REFGUID, LPDIRECTINPUTDEVICE8A *, LPUNKNOWN);
static HRESULT STDMETHODCALLTYPE h_GDS(IDirectInputDevice8A *d, DWORD n, LPVOID p)
{
    static int once; memset(p, 0, n); if (once != (int)n) { once = n; glog("GetDeviceState %u", n); }
    if (n == 256) memcpy(p, g_key, 256);
    else if (n == 16 || n == 20) { LONG *l = (LONG *)p; EnterCriticalSection(&g_lcs); l[0] = g_dx; l[1] = g_dy; g_dx = g_dy = 0; LeaveCriticalSection(&g_lcs); memcpy(l + 3, g_btn, n - 12); }
    return DI_OK;
}
static HRESULT STDMETHODCALLTYPE h_GDD(IDirectInputDevice8A *d, DWORD n, LPDIDEVICEOBJECTDATA p, LPDWORD c, DWORD f) { static int once; if (!once) { once = 1; glog("GetDeviceData %u", *c); } *c = 0; return DI_OK; }
static HRESULT STDMETHODCALLTYPE h_Acq(IDirectInputDevice8A *d) { return DI_OK; }
static HRESULT STDMETHODCALLTYPE h_Coop(IDirectInputDevice8A *d, HWND h, DWORD f) { return DI_OK; }
static HRESULT STDMETHODCALLTYPE h_CD(IDirectInput8A *t, REFGUID g, LPDIRECTINPUTDEVICE8A *o, LPUNKNOWN u)
{
    HRESULT r = o_CD(t, g, o, u); void **v; glog("CreateDevice %x %x", g->Data1, r);
    if (SUCCEEDED(r) && !o_GDS) { v = *(void ***)*o; MH_CreateHook(v[9], h_GDS, (void **)&o_GDS); MH_CreateHook(v[10], h_GDD, (void **)&o_GDD); MH_CreateHook(v[7], h_Acq, (void **)&o_Acq); MH_CreateHook(v[13], h_Coop, (void **)&o_Coop); MH_EnableHook(MH_ALL_HOOKS); }
    return r;
}
static HRESULT(WINAPI *o_DI)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
static HRESULT WINAPI h_DI(HINSTANCE i, DWORD v, REFIID r, LPVOID *o, LPUNKNOWN u)
{
    HRESULT x = o_DI(i, v, r, o, u); if (SUCCEEDED(x) && !o_CD) { MH_CreateHook((*(void ***)*o)[3], h_CD, (void **)&o_CD); MH_EnableHook((*(void ***)*o)[3]); } return x;
}
static LONG WINAPI veh(EXCEPTION_POINTERS *e)
{
    static int n; DWORD c = e->ExceptionRecord->ExceptionCode;
    if (c == 0x80000004) {
        DWORD ip = e->ContextRecord->Eip, *s = (DWORD *)e->ContextRecord->Esp; int i, k = 0;
        for (i = 0; i < g_nhit; i++) if (g_hit[i].ip == ip) break;
        if (i == g_nhit && g_nhit < 255) { int j; g_hit[i].ip = ip; g_hit[i].n = 0; for (j = 0; j < 600 && k < 10; j++) if (INX(s[j]) && ((BYTE *)s[j])[-5] == 0xe8) g_hit[i].st[k++] = s[j] - g_b0; g_nhit++; }
        g_hit[i].n++; e->ContextRecord->Dr6 = 0; return EXCEPTION_CONTINUE_EXECUTION;
    }
    if ((c == 0xc0000005 || c == 0xc000001d || c == 0xc00000fd) && n++ < 5) { DWORD *s = (DWORD *)e->ContextRecord->Esp; int i; glog("EXC %x at %p(%x) addr %x", c, e->ExceptionRecord->ExceptionAddress, (DWORD)e->ExceptionRecord->ExceptionAddress - g_b0, e->ExceptionRecord->ExceptionInformation[1]); for (i = 0; i < 200; i++) if (INX(s[i])) glog("  st %x", s[i] - g_b0); }
    return EXCEPTION_CONTINUE_SEARCH;
}
static void stk(const char *w, void *a) { DWORD *s = (DWORD *)a; int i, n = 0; char b[900]; b[0] = 0; for (i = 0; i < 600 && n < 40; i++) if (INX(s[i])) n++, sprintf(b + strlen(b), " %x", s[i] - g_b0); glog("%s stack:%s", w, b); }
static void(WINAPI *o_EP)(UINT); static void WINAPI h_EP(UINT c) { glog("ExitProcess %d", c); stk("exit", &c); o_EP(c); }
static int(WINAPI *o_MB)(HWND, LPCSTR, LPCSTR, UINT); static int WINAPI h_MB(HWND h, LPCSTR a, LPCSTR b, UINT c) { glog("MessageBox %s / %s", a, b); stk("mb", &h); return 1; }
static HMODULE(WINAPI *o_LLE)(LPCSTR, HANDLE, DWORD); static HMODULE WINAPI h_LLE(LPCSTR n, HANDLE a, DWORD f) { HMODULE r = o_LLE(n, a, f); if (!r) { char c[260]; GetCurrentDirectoryA(260, c); glog("LoadLibraryEx FAIL %s cwd=%s", n, c); } return r; }
static char(__cdecl *o_SI)(void); static char __cdecl h_SI(void) { char r = o_SI(); glog("SteamAPI_Init -> %d", r); return r; }
static char(__cdecl *o_SR)(int); static char __cdecl h_SR(int a) { char r = o_SR(a); glog("RestartAppIfNecessary %d -> %d", a, r); return r; }
static void(WINAPI *o_ODS)(LPCSTR); static void WINAPI h_ODS(LPCSTR a) { glog("ODS %s", a); o_ODS(a); }
static HMODULE(WINAPI *o_LLA)(LPCSTR); static HMODULE WINAPI h_LLA(LPCSTR n) { HMODULE r = o_LLA(n); if (r && strstr(n, "steam_api") && !o_SI) { MH_CreateHookApi(L"steam_api", "SteamAPI_Init", h_SI, (void **)&o_SI); MH_CreateHookApi(L"steam_api", "SteamAPI_RestartAppIfNecessary", h_SR, (void **)&o_SR); MH_CreateHookApi(L"kernel32", "OutputDebugStringA", h_ODS, (void **)&o_ODS); MH_EnableHook(MH_ALL_HOOKS); } if (!r) { char c[260]; GetCurrentDirectoryA(260, c); glog("LoadLibraryA FAIL %s cwd=%s err=%u", n, c, GetLastError()); } return r; }
/* Claude アプリから起動すると HKCU が写しになり、Steam の稼働番号が 0 に見える。HKLM の本物を返す */
static LONG(WINAPI *o_RQ)(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
static LONG WINAPI h_RQ(HKEY k, LPCSTR n, LPDWORD r, LPDWORD t, LPBYTE d, LPDWORD c)
{
    LONG x = o_RQ(k, n, r, t, d, c); HKEY h; DWORD v = 0, z = 4;
    if (!x && n && d && !_stricmp(n, "pid") && !*(DWORD *)d && !RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Valve\\Steam", 0, KEY_READ, &h)) { if (!o_RQ(h, "SteamPID", 0, 0, (BYTE *)&v, &z)) { *(DWORD *)d = v; glog("steam pid %u", v); } RegCloseKey(h); }
    return x;
}
void test_init(void)
{
    char *p; InitializeCriticalSection(&g_lcs); g_b0 = (DWORD)GetModuleHandleA(0) - 0x400000;
    GetModuleFileNameA(0, g_t, MAX_PATH); p = strrchr(g_t, '\\'); *p = 0; p = strrchr(g_t, '\\'); strcpy(p, "\\_jp\\test\\");
    sprintf(g_title, "SEV2JP-TEST %u", GetCurrentProcessId()); glog("==== start %s", GetCommandLineA());
    AddVectoredExceptionHandler(1, veh);
#define U(n) MH_CreateHookApi(L"user32", #n, h_##n, (void **)&o_##n)
    U(CreateWindowExA); U(SetWindowTextA); U(ShowWindow); U(SetForegroundWindow); U(GetForegroundWindow); U(SetWindowPos); U(MoveWindow); U(SetCursorPos); U(ClipCursor); U(GetCursorPos); U(GetAsyncKeyState); U(GetKeyState); U(GetSystemMetrics);
    MH_CreateHookApi(L"shell32", "SHGetFolderPathA", h_SHGetFolderPathA, (void **)&o_SHGetFolderPathA); { static void *x; MH_CreateHookApi(L"shell32", "SHGetFolderPathAndSubDirA", h_Sub, &x); }
    MH_CreateHookApi(L"kernel32", "LoadLibraryExA", h_LLE, (void **)&o_LLE); MH_CreateHookApi(L"kernel32", "LoadLibraryA", h_LLA, (void **)&o_LLA);
    MH_CreateHookApi(L"kernel32", "CreateMutexA", h_CMA, (void **)&o_CMA);
    MH_CreateHookApi(L"kernel32", "ExitProcess", h_EP, (void **)&o_EP); MH_CreateHookApi(L"user32", "MessageBoxA", h_MB, (void **)&o_MB);
    MH_CreateHookApi(L"advapi32", "RegQueryValueExA", h_RQ, (void **)&o_RQ);
    MH_CreateHookApi(L"dinput8", "DirectInput8Create", h_DI, (void **)&o_DI);
    CloseHandle(CreateThread(0, 0, th, 0, 0, 0));
}
#endif
