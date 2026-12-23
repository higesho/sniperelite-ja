/* Sniper Elite V2 日本語化 DLL
 *  1. CreateFileA を見張り、文章ファイル（Text\…\名前_言語.asr）の代わりに、DLL に入れた訳で組み直した
 *     一時ファイル（閉じると消える）を開かせる。ゲームのファイルは書き換えない。
 *  2. 日本語の折り返し（linebreak.c）と、字幕の設定（subopt.c）。ムービーの字幕はゲーム自身が出す。
 * 番地は持たない。差し込み先はすべて名前か中身で探し、見つからなければその差し込みだけをやめる。 */
#include "sejp.h"
#include "minhook/include/MinHook.h"
void proxy_init(void);
HINSTANCE g_inst;
int patch_bytes(void *at, const void *d, size_t n)
{
    DWORD o;
    if (!VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &o)) return 0;
    memcpy(at, d, n);
    VirtualProtect(at, n, o, &o);
    FlushInstructionCache(GetCurrentProcess(), at, n);
    return 1;
}
typedef HANDLE(WINAPI *CFA_t)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static CFA_t o_CFA;
static __declspec(thread) int g_busy;

/* Text\ の下の「名前_言語.asr」か。base に名前を返す */
static int text_file(const char *n, char *base)
{
    const char *p, *s = n, *u = 0; int in = 0;
    for (p = n; *p; p++) {
        if (*p == '\\' || *p == '/') {
            if (p - s == 4 && !_strnicmp(s, "Text", 4)) in = 1;
            s = p + 1; u = 0;
        } else if (*p == '_') u = p;
    }
    if (!in || !u || p - u < 6 || _stricmp(p - 4, ".asr") || u - s > 60) return 0;
    memcpy(base, s, u - s); base[u - s] = 0;
    return 1;
}
static HANDLE jp_open(const char *n, const char *base, DWORD acc, DWORD fl)
{
    char dir[MAX_PATH], tmp[MAX_PATH]; uint8_t *d = 0, *o = 0; uint32_t m; DWORD sz, r = 0; HANDLE h, t, res = INVALID_HANDLE_VALUE;
    h = o_CFA(n, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return h;
    sz = GetFileSize(h, 0);
    if (sz != INVALID_FILE_SIZE && sz < 0x4000000 && (d = (uint8_t *)malloc(sz + 1)) && ReadFile(h, d, sz, &r, 0) && r == sz)
        o = text_rebuild(base, d, sz, &m);
    CloseHandle(h); free(d);
    if (!o) return res;
    if (GetTempPathA(MAX_PATH - 20, dir) && GetTempFileNameA(dir, "sej", 0, tmp)) {
        t = o_CFA(tmp, GENERIC_WRITE | DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, 0);
        if (t != INVALID_HANDLE_VALUE) {
            if (WriteFile(t, o, m, &r, 0) && r == m)
                res = o_CFA(tmp, acc, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, fl, 0);
            CloseHandle(t);
        }
    }
    free(o);
    return res;
}
static HANDLE WINAPI h_CFA(LPCSTR n, DWORD acc, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD cd, DWORD fl, HANDLE t)
{
    char base[64];
#ifdef SEJP_TEST
    char alt[MAX_PATH]; if (n && test_map(n, alt)) n = alt;
    if (n && !g_busy) { g_busy = 1; if (!strstr(n, "\\_jp\\")) glog("open %s acc=%x cd=%x fl=%x", n, acc, cd, fl); g_busy = 0; }
#endif
    if (n && !g_busy) subopt_open(n, (acc & GENERIC_WRITE) != 0);
    if (n && !g_busy && !(acc & GENERIC_WRITE) && cd == OPEN_EXISTING && text_file(n, base)) {
        HANDLE h;
        g_busy = 1; h = jp_open(n, base, acc, fl); g_busy = 0;   /* 文章はどのムービーよりも先に読まれる */
        if (h != INVALID_HANDLE_VALUE) return h;
    }
    return o_CFA(n, acc, sh, sa, cd, fl, t);
}
static void init(void)
{
    char exe[MAX_PATH], *e;
    GetModuleFileNameA(0, exe, MAX_PATH);
    e = strrchr(exe, '\\');
    if (!e || _strnicmp(e + 1, "SniperEliteV2", 13)) return;
    if (!text_load() || MH_Initialize() != MH_OK) return;
    MH_CreateHookApi(L"kernel32", "CreateFileA", h_CFA, (void **)&o_CFA);
#ifdef SEJP_TEST
    test_init();
#endif
    linebreak_init();
    subopt_init();
    MH_EnableHook(MH_ALL_HOOKS);
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID x)
{
    (void)x;
    if (r == DLL_PROCESS_ATTACH) { g_inst = h; DisableThreadLibraryCalls(h); proxy_init(); init(); }
    return TRUE;
}
