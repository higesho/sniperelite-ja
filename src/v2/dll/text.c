/* 訳文（DLL に入れたリソース）と、文章ファイル（Asura の HTXT）の組み直し
 * リソース 1: u32 件数, { u32 ファイル名の FNV, u32 識別名のハッシュ, u32 位置（字）, u32 長さ（字） }…, UTF-16 の本文
 * リソース 2: ムービーの字幕（UTF-16）。ファイル名<TAB>始まり<TAB>終わり<TAB>文 */
#include "sejp.h"
typedef struct { uint32_t file, key, off, len; } Ent;
static const Ent *g_ent; static uint32_t g_n; static const WCHAR *g_str;

static const void *res(int id, DWORD *n)
{
    HRSRC r = FindResourceA(g_inst, MAKEINTRESOURCEA(id), (LPCSTR)RT_RCDATA);
    if (!r) return 0;
    *n = SizeofResource(g_inst, r);
    return LockResource(LoadResource(g_inst, r));
}
int text_load(void)
{
    DWORD n; const uint32_t *p = (const uint32_t *)res(1, &n);
    if (!p) return 0;
    g_n = *p; g_ent = (const Ent *)(p + 1); g_str = (const WCHAR *)(g_ent + g_n);
    return g_n != 0;
}
static uint32_t fnv(const char *s)
{
    uint32_t h = 2166136261u;
    for (; *s; s++) h = (h ^ (uint8_t)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s)) * 16777619u;
    return h;
}
static const Ent *find(uint32_t f, uint32_t k)
{
    int a = 0, b = (int)g_n - 1;
    while (a <= b) {
        int m = (a + b) / 2; const Ent *e = &g_ent[m];
        if (e->file == f && e->key == k) return e;
        if (e->file < f || e->file == f && e->key < k) a = m + 1; else b = m - 1;
    }
    return 0;
}
static uint32_t rd(const uint8_t *p) { return *(const uint32_t *)p; }

/* base: "Menu_En" から後ろの _En を取った名前。だめなら 0 */
uint8_t *text_rebuild(const char *base, const uint8_t *d, uint32_t n, uint32_t *out)
{
    uint32_t f = fnv(base), cnt, i, p, q, end, hit = 0, cap = n; uint8_t *o;
    if (n < 36 || memcmp(d, "Asura   HTXT", 12)) return 0;
    end = 8 + rd(d + 12); cnt = rd(d + 24);
    if (end > n || rd(d + 16) != 2 && rd(d + 16) != 3) return 0;
    for (i = 0; i < g_n; i++) if (g_ent[i].file == f) cap += g_ent[i].len * 2 + 8;
    o = (uint8_t *)malloc(cap); if (!o) return 0;
    memcpy(o, d, 36); p = q = 36;
    for (i = 0; i < cnt; i++) {
        uint32_t k, l; const Ent *e;
        if (p + 8 > end) goto bad;
        k = rd(d + p); l = rd(d + p + 4); p += 8;
        if (l > (end - p) / 2) goto bad;
        e = find(f, k);
        if (e) {
            uint32_t m = e->len + 1; m += m & 1;
            *(uint32_t *)(o + q) = k; *(uint32_t *)(o + q + 4) = m; q += 8;
            memset(o + q, 0, m * 2); memcpy(o + q, g_str + e->off, e->len * 2); q += m * 2; hit++;
        } else { memcpy(o + q, d + p - 8, 8 + l * 2); q += 8 + l * 2; }
        p += l * 2;
    }
    *(uint32_t *)(o + 32) = q - 36 - cnt * 8;           /* 本文のバイト数 */
    memcpy(o + q, d + p, n - p);
    *(uint32_t *)(o + 12) = end - 8 + q - p;            /* チャンクの大きさ */
    *out = n + q - p;
    glog("text %s: %u/%u", base, hit, cnt);
    return o;
bad:
    free(o); return 0;
}
