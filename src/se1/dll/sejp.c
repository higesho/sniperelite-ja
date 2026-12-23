/* Sniper Elite (2005) 日本語化 DLL（winmm.dll の代理）
 *  ゲームのファイルは書き換えない。winmm.dll と SniperElite_JP を消せば英語に戻る。
 *  書き換える場所は固定の番地で持たず、署名で探して決める（sigs.h）。API は IAT を名前で探す。
 */
#define SIGS_TABLE
#include "sejp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "minhook/include/MinHook.h"

void proxy_init(void);
char g_dir[MAX_PATH];
uint32_t g_addr[S_COUNT];
static uint32_t g_text_lo, g_text_hi;

static void wr_mem(uint32_t a, const void *p, int n)
{
    DWORD old;
    VirtualProtect((void *)a, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void *)a, p, n);
    VirtualProtect((void *)a, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)a, n);
}
int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old)
{
    uint8_t *b = (uint8_t *)mod;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dd.VirtualAddress);
    if (!dd.VirtualAddress) return 0;
    for (; d->Name; d++) {
        IMAGE_THUNK_DATA *ot, *t;
        if (_stricmp((char *)(b + d->Name), dll) || !d->OriginalFirstThunk) continue;
        ot = (IMAGE_THUNK_DATA *)(b + d->OriginalFirstThunk);
        t = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        for (; ot->u1.AddressOfData; ot++, t++) {
            if (IMAGE_SNAP_BY_ORDINAL(ot->u1.Ordinal)) continue;
            if (strcmp((char *)((IMAGE_IMPORT_BY_NAME *)(b + ot->u1.AddressOfData))->Name, fn)) continue;
            if (old) *old = (void *)t->u1.Function;
            { uint32_t v = (uint32_t)nf; wr_mem((uint32_t)&t->u1.Function, &v, 4); }
            return 1;
        }
    }
    glog("iat %s %s なし", dll, fn);
    return 0;
}

/* ---- 検索式の位置決め: 一致がちょうど 1 か所のときだけ採る ---- */
static uint32_t sig_find(const Sig *g)
{
    uint8_t b[200], m[200]; int n = 0, hits = 0, i; const char *p = g->pat; uint32_t a, hit = 0;
    while (*p && n < 200) {
        if (*p == ' ') { p++; continue; }
        if (p[0] == '?') { b[n] = 0; m[n++] = 0; p += 2; continue; }
        { char h[3]; h[0] = p[0]; h[1] = p[1]; h[2] = 0; b[n] = (uint8_t)strtoul(h, 0, 16); m[n++] = 1; p += 2; }
    }
    for (a = g_text_lo; a + n <= g_text_hi; a++) {
        const uint8_t *c = (const uint8_t *)a;
        if (c[0] != b[0]) continue;
        for (i = 0; i < n; i++) if (m[i] && c[i] != b[i]) break;
        if (i < n) continue;
        if (++hits > 1) break;
        hit = a;
    }
    glog("sig %s: %d hits %08x", g->name, hits, hit + g->off);
    return hits == 1 ? hit + g->off : 0;
}
static int resolve(void)
{
    HMODULE exe = GetModuleHandleA(0);
    IMAGE_NT_HEADERS *h = (IMAGE_NT_HEADERS *)((char *)exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(h); int i, ok = 1;
    for (i = 0; i < h->FileHeader.NumberOfSections; i++)
        if (!strncmp((char *)sec[i].Name, ".text", 8)) { g_text_lo = (uint32_t)exe + sec[i].VirtualAddress; g_text_hi = g_text_lo + sec[i].Misc.VirtualSize; }
    if (!g_text_lo) return 0;
    for (i = 0; i < S_COUNT; i++) if (!(g_addr[i] = sig_find(&g_sigs[i]))) ok = 0;
    return ok;
}

uint8_t *load_file(const char *path, DWORD *n)
{
    HANDLE h = (o_cfa ? o_cfa : CreateFileA)(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); uint8_t *b; DWORD k = 0;
    if (h == INVALID_HANDLE_VALUE) return 0;
    *n = GetFileSize(h, 0); b = (uint8_t *)malloc(*n + 4);
    if (b && (!ReadFile(h, b, *n, &k, 0) || k != *n)) { free(b); b = 0; }
    CloseHandle(h);
    if (b) memset(b + *n, 0, 4);
    return b;
}

/* ---- 折り返し ---- */
#define NOHEAD L"、。，．・：；？！゛゜ヽヾゝゞ々ー’”）〕］｝〉》」』】ぁぃぅぇぉっゃゅょゎァィゥェォッャュョヮヵヶ…‥～％%,.!?:;)'\""
#define NOTAIL L"‘“（〔［｛〈《「『【("
static int is_jp(wchar_t c) { return (c >= 0x3000 && c <= 0x9fff) || (c >= 0xff00 && c <= 0xffef); }
static int in_set(wchar_t c, const wchar_t *t) { return c && wcschr(t, c) != 0; }
static int kata(wchar_t c) { return (c >= 0x30a1 && c <= 0x30fa) || c == L'ー'; }
int can_break(wchar_t a, wchar_t b)     /* a と次の b の間で折れるか */
{
    if (a == L' ' || !b || b == L' ' || b == L'\n') return 1;
    if (!is_jp(a) && !is_jp(b)) return a == L'-';
    if (in_set(b, NOHEAD) || in_set(a, NOTAIL)) return 0;
    if (kata(a) && kata(b)) return 0;   /* カタカナ語の途中では折らない */
    return 1;
}
typedef wchar_t *(__cdecl *Wrap_t)(wchar_t *, float, float, float *);
static Wrap_t o_wrap;
/* 1 字の幅は、元の関数に 1 字だけ渡してゲーム自身に測らせる（特殊記号の幅や字間もそのまま入る） */
static float cw(wchar_t c, float size) { wchar_t b[2]; float w = 0; b[0] = c; b[1] = 0; o_wrap(b, 1e9f, size, &w); return w; }
static wchar_t *__cdecl h_wrap(wchar_t *s, float maxw, float size, float *out)
{
    wchar_t *p, *brk = 0, *kb = 0; float x = 0, bx = 0, kx = 0, w;
    for (p = s; *p && *p != L'\n' && !is_jp(*p); p++) ;
    if (!is_jp(*p)) return o_wrap(s, maxw, size, out);
    for (p = s; *p; p++) {
        if (*p == L'\n') { *out = x; return p + 1; }
        w = cw(*p, size);
        if (x + w > maxw && p > s && *p != L' ') {
            if (brk) { *out = bx; return brk; }
            if (kb) { *out = kx; return kb; }
            *out = x; return p;
        }
        if (*p == L' ') { brk = p + 1; bx = x; }
        x += w;
        if (*p != L' ' && p[1] && p[1] != L' ' && can_break(p[0], p[1])) { brk = p + 1; bx = x; }
        if (p[1] && !in_set(p[1], NOHEAD)) { kb = p + 1; kx = x; }
    }
    *out = x; return p;
}

/* ---- ファイル ---- */
CFA_t o_cfa;
static HANDLE WINAPI h_cfa(LPCSTR path, DWORD acc, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD fl, HANDLE t)
{
    char buf[MAX_PATH]; const char *q = path; HANDLE h;
    if (path && !(acc & GENERIC_WRITE) && disp == OPEN_EXISTING) q = redirect(path, buf);
#ifdef SEJP_TEST
    { extern char g_level[16]; char *m; static char lb[MAX_PATH]; if (path && g_level[0] && strlen(path) < MAX_PATH) { strcpy(lb, path); CharLowerA(lb); if ((m = strstr(lb, "\\level01a.")) != 0) { memcpy(m + 1, g_level, 8); q = lb; } } }
#endif
    h = o_cfa(q, acc, sh, sa, disp, fl, t);
    if (h == INVALID_HANDLE_VALUE && q != path) h = o_cfa(path, acc, sh, sa, disp, fl, t);
#ifdef SEJP_TEST
    { DWORD e = GetLastError(); glog("open %s%s%s %x %d", path ? path : "(null)", q != path ? " => " : "", q != path ? q : "", acc, h != INVALID_HANDLE_VALUE); SetLastError(e); }
#endif
    return h;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r)
{
    if (why == DLL_PROCESS_ATTACH) {
        char *p; HMODULE exe = GetModuleHandleA(0); uint8_t jmp = 0xeb;
        DisableThreadLibraryCalls(h); proxy_init();
        GetModuleFileNameA(h, g_dir, MAX_PATH - 40); p = strrchr(g_dir, '\\'); if (p) strcpy(p + 1, "SniperElite_JP\\");
#ifdef SEJP_TEST
        test_init();
#endif
        {   /* データが無ければ何もしない */
            char q[MAX_PATH]; sprintf(q, "%stext.tsv", g_dir);
            if (GetFileAttributesA(q) == INVALID_FILE_ATTRIBUTES) return TRUE;
        }
        if (!resolve() || *(uint8_t *)g_addr[S_HYPH] != 0x74 || MH_Initialize() > MH_ERROR_ALREADY_INITIALIZED) return TRUE;
        if (MH_CreateHook((void *)g_addr[S_WRAP], h_wrap, (void **)&o_wrap) != MH_OK || MH_EnableHook((void *)g_addr[S_WRAP]) != MH_OK) return TRUE;
        wr_mem(g_addr[S_HYPH], &jmp, 1);        /* 語の途中で折ったときに足されるハイフンを止める */
        iat_hook(exe, "KERNEL32.dll", "CreateFileA", h_cfa, (void **)&o_cfa);
        movie_init(exe);
        glog("installed");
    }
    return TRUE;
}
