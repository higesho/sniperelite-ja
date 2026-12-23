/* 文字のファイル（Text\*.asr）とフォントの表を、利用者の手元の原本から訳入りで作り直して読ませる。
 *  原本は書き換えない。作った写しは SniperElite_JP\cache（書けなければ一時フォルダ）に置く。 */
#include "sejp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct { char f; int idx; uint32_t hash; const uint8_t *s; int n; } Tr;    /* s: UTF-16、n: 0 終わりを含む字数 */
static Tr *g_tr; static int g_ntr = -1;
static uint32_t fnv(const uint8_t *p, int n) { uint32_t h = 2166136261u; while (n--) h = (h ^ *p++) * 16777619u; return h; }
static void load_tr(void)
{
    char p[MAX_PATH]; uint8_t *d; DWORD n; WCHAR *w, *q, *e, *o; int cap = 4096;
    g_ntr = 0; sprintf(p, "%stext.tsv", g_dir); if (!(d = load_file(p, &n))) return;
    w = (WCHAR *)calloc(n + 2, 2); g_tr = (Tr *)calloc(cap, sizeof *g_tr); if (!w || !g_tr) { free(d); return; }
    MultiByteToWideChar(CP_UTF8, 0, (char *)d, n, w, n + 1); free(d);
    for (q = *w == 0xfeff ? w + 1 : w; *q; q = e) {
        WCHAR *a, *b; Tr *t;
        e = wcschr(q, L'\n'); if (e) *e++ = 0; else e = q + wcslen(q);
        if (*q == L'#' || q[1] != L':' || !(a = wcschr(q, L'\t')) || !(b = wcschr(a + 1, L'\t'))) continue;
        if (g_ntr >= cap) break;
        t = &g_tr[g_ntr++]; t->f = (char)*q; t->idx = _wtoi(q + 2); t->hash = wcstoul(a + 1, 0, 16); t->s = (uint8_t *)(o = b + 1);
        for (q = o; *q && *q != L'\r'; q++) if (*q == L'\\' && q[1] == L'n') { *o++ = L'\n'; q++; } else *o++ = *q;
        *o++ = 0; t->n = (int)(o - (WCHAR *)t->s);
    }
    glog("text %d", g_ntr);
}
static const Tr *find_tr(char f, int idx, uint32_t h)
{
    int i, k = -1;
    for (i = 0; i < g_ntr; i++) if (g_tr[i].hash == h) { if (g_tr[i].f == f && g_tr[i].idx == idx) return &g_tr[i]; if (k < 0 && g_tr[i].f == f) k = i; }
    return k < 0 ? 0 : &g_tr[k];
}
#define U32(p) (*(uint32_t *)(p))
/* 文字の入ったかたまり LTXT / PTXT / HTXT の文を差し替える。形が想定と違えば 0（英語のまま） */
static uint8_t *conv_text(char f, const uint8_t *d, DWORD n, DWORD *out)
{
    DWORD o = 8, k = 8, cap = n * 3 + 65536; uint8_t *r;
    if (n < 24 || memcmp(d, "Asura   ", 8) || !(r = (uint8_t *)calloc(cap, 1))) return 0;
    memcpy(r, d, 8);
    while (o + 16 <= n && U32(d + o)) {
        uint32_t len = U32(d + o + 4), q = o + 16, end = o + len, c, i, k0 = k; int hx = 0;
        if (len < 16 || end > n) goto bad;
        if (k + len + 65536 > cap) goto bad;
        if (!memcmp(d + o, "LTXT", 4)) { c = U32(d + q); q += 4; }
        else if (!memcmp(d + o, "PTXT", 4)) { c = U32(d + q + 4); q += 12; q += ((uint32_t)strnlen((char *)d + q, end - q) + 4) & ~3u; }
        else if (!memcmp(d + o, "HTXT", 4)) { c = U32(d + q); q += 4; hx = 1; }
        else { memcpy(r + k, d + o, len); k += len; o = end; continue; }
        if (q > end) goto bad;
        memcpy(r + k, d + o, q - o); k += q - o;
        for (i = 0; i < c; i++) {
            uint32_t l, m; const Tr *t;
            if (q + 4 + 4 * hx > end) goto bad;
            if (hx) { memcpy(r + k, d + q, 4); q += 4; k += 4; }
            l = U32(d + q); q += 4; if (l > 0x10000 || q + l * 2 > end) goto bad;
            for (m = l; m && !*(uint16_t *)(d + q + m * 2 - 2); m--) ;
            t = m ? find_tr(f, (int)i, fnv(d + q, m * 2)) : 0;
            if (k + (t ? (uint32_t)t->n : l) * 2 + 4 + (end - q) > cap) goto bad;
            if (t) { U32(r + k) = t->n; memcpy(r + k + 4, t->s, t->n * 2); k += 4 + t->n * 2; }
            else { U32(r + k) = l; memcpy(r + k + 4, d + q, l * 2); k += 4 + l * 2; }
            q += l * 2;
        }
        memcpy(r + k, d + q, end - q); k += end - q;
        U32(r + k0 + 4) = k - k0; o = end;
    }
    if (k + (n - o) > cap) goto bad;
    memcpy(r + k, d + o, n - o); *out = k + n - o;
    return r;
bad:
    free(r); return 0;
}
/* フォントの表: 元のページの前に日本語のページ（font.bin）を足す */
static uint8_t *conv_font(const uint8_t *d, DWORD n, DWORD *out)
{
    char p[MAX_PATH]; uint8_t *j, *r; DWORD m; uint32_t len, hd = 8 + 16 + 0x64 + 8;
    if (n < hd + 16 || memcmp(d, "Asura   FONT", 12) || U32(d + 16) != 2) return 0;
    len = U32(d + 12); if (8 + len > n || U32(d + hd - 4) > 64) return 0;
    sprintf(p, "%sfont.bin", g_dir); if (!(j = load_file(p, &m)) || m < 8 || U32(j) != 0x464a4553) return 0;
    if ((r = (uint8_t *)malloc(n + m))) {
        memcpy(r, d, hd); memcpy(r + hd, j + 8, m - 8); memcpy(r + hd + m - 8, d + hd, n - hd);
        U32(r + 12) = len + m - 8; U32(r + hd - 4) += U32(j + 4); *out = n + m - 8;
    }
    free(j); return r;
}

static const struct { const char *name; char f; } FILES[] = { { "text\\english.asr", 'E' }, { "text\\pc_text_eng.asr", 'P' }, { "text\\radioeng.asr", 'R' }, { "text\\sm_eng.asr", 'S' }, { "text\\sspk_eng.asr", 'K' }, { "fonts\\sniper2_36_bold.asr", 'F' } };
static char g_done[6][MAX_PATH]; static CRITICAL_SECTION g_cs; static LONG g_csi;
static int write_out(const char *p, const uint8_t *b, DWORD n)
{
    HANDLE h = o_cfa(p, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); DWORD k = 0; int ok;
    if (h == INVALID_HANDLE_VALUE) return 0;
    ok = WriteFile(h, b, n, &k, 0) && k == n; CloseHandle(h); return ok;
}
static const char *make(int i, const char *path)
{
    uint8_t *d, *r; DWORD n, m = 0; char p[MAX_PATH]; const char *nm = strchr(FILES[i].name, '\\') + 1;
    if (g_done[i][0]) return g_done[i][0] == '?' ? 0 : g_done[i];
    strcpy(g_done[i], "?");
    if (g_ntr < 0) load_tr();
    if (!g_ntr || !(d = load_file(path, &n))) return 0;
    r = FILES[i].f == 'F' ? conv_font(d, n, &m) : conv_text(FILES[i].f, d, n, &m);
    free(d); if (!r) { glog("conv %s 失敗", path); return 0; }
    sprintf(p, "%scache", g_dir); CreateDirectoryA(p, 0); sprintf(p, "%scache\\%s", g_dir, nm);
    if (!write_out(p, r, m)) { char t[MAX_PATH]; p[0] = 0; if (GetTempPathA(MAX_PATH - 60, t)) { sprintf(p, "%ssejp_%s", t, nm); if (!write_out(p, r, m)) p[0] = 0; } }
    free(r); if (!p[0]) return 0;
    strcpy(g_done[i], p); return g_done[i];
}
static int tail_is(const char *s, const char *e)
{
    size_t a = strlen(s), b = strlen(e), i;
    if (a < b || (a > b && s[a - b - 1] != '\\' && s[a - b - 1] != '/')) return 0;
    for (i = 0, s += a - b; i < b; i++) { char c = s[i] == '/' ? '\\' : (char)tolower((uint8_t)s[i]); if (c != e[i]) return 0; }
    return 1;
}
const char *redirect(const char *path, char *buf)
{
    const char *b = path, *q; int i; size_t l = strlen(path);
#ifdef SEJP_TEST
    if (g_en) return path;
#endif
    if (l < 8 || l >= MAX_PATH) return path;
    if (!_stricmp(path + l - 4, ".dds") || !_stricmp(path + l - 4, ".tga")) {
        for (q = path; *q; q++) if (*q == '\\' || *q == '/') b = q + 1;
        if (_strnicmp(b, "sejp_", 5) || strlen(b) > 30) return path;
        sprintf(buf, "%s%s", g_dir, b); strcpy(buf + strlen(buf) - 4, ".dds"); return buf;
    }
    if (_stricmp(path + l - 4, ".asr")) return path;
    for (i = 0; i < 6; i++) if (tail_is(path, FILES[i].name)) {
        const char *r;
        if (!InterlockedCompareExchange(&g_csi, 1, 0)) { InitializeCriticalSection(&g_cs); g_csi = 2; }
        while (g_csi != 2) Sleep(0);
        EnterCriticalSection(&g_cs); r = make(i, path); LeaveCriticalSection(&g_cs);
        return r ? r : path;
    }
    return path;
}
