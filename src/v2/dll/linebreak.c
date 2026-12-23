/* 日本語の折り返し。
 * ゲームは言語ごとに「この 2 文字の間で行を切ってよいか」と「単語の途中で切ったらハイフンを付けるか」を
 * 関数で決めている。英語版ではどちらも欧文の決まりなので、日本語の決まり（禁則）に差し替える。 */
#include "sejp.h"
#include "minhook/include/MinHook.h"

uint8_t *code_find(const char *pat, int *cnt)
{
    uint8_t b[96], m[96], *base = (uint8_t *)GetModuleHandleA(0), *p, *e, *hit = 0; int n = 0, i, s;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_SECTION_HEADER *sh = IMAGE_FIRST_SECTION(nt);
    for (; *pat && n < 96; ) {
        if (*pat == ' ') { pat++; continue; }
        if (*pat == '?') { m[n] = 0; b[n++] = 0; pat += 2; continue; }
        b[n] = (uint8_t)strtoul(pat, 0, 16); m[n++] = 1; pat += 2;
    }
    *cnt = 0;
    for (s = 0; s < nt->FileHeader.NumberOfSections; s++) {
        if (!(sh[s].Characteristics & IMAGE_SCN_MEM_EXECUTE) || sh[s].Misc.VirtualSize < (DWORD)n) continue;
        p = base + sh[s].VirtualAddress; e = p + sh[s].Misc.VirtualSize - n;
        for (; p <= e; p++) {
            if (*p != b[0]) continue;
            for (i = 1; i < n && (!m[i] || p[i] == b[i]); i++) ;
            if (i == n) { hit = p; ++*cnt; }
        }
    }
    return *cnt == 1 ? hit : 0;
}
static int in(const wchar_t *s, unsigned c) { return c && c < 0x10000 && wcschr(s, (wchar_t)c) != 0; }
static int wide(unsigned c) { return (c >= 0x2E80 && c < 0xA000) || (c >= 0xE000 && c < 0xFB00) || (c >= 0xFF00 && c < 0xFFF0); }
static const wchar_t NOHEAD[] =   /* 行頭に置かない: 、。，．・：；？！ー）」』】〕］｝》〉”’…‥々ゝゞ％ と小書きのかな */
    L"\x3001\x3002\xFF0C\xFF0E\x30FB\xFF1A\xFF1B\xFF1F\xFF01\x30FC\xFF09\x300D\x300F\x3011\x3015\xFF3D\xFF5D\x300B\x3009\x201D\x2019\x2026\x2025\x3005\x309D\x309E\xFF05\x2015\x2014\xFF5E\x301C"
    L"\x3041\x3043\x3045\x3047\x3049\x3063\x3083\x3085\x3087\x308E\x30A1\x30A3\x30A5\x30A7\x30A9\x30C3\x30E3\x30E5\x30E7\x30EE\x30F5\x30F6!),.:;?]}%";
static const wchar_t NOTAIL[] = L"\xFF08\x300C\x300E\x3010\x3014\xFF3B\xFF5B\x300A\x3008\x201C\x2018([{";
/* 字の種類: 1=ひらがな 2=カタカナ 3=漢字 4=句読点・括弧など 5=英数字 6=ボタンアイコン */
static int kind(unsigned c)
{
    if (c >= 0x3041 && c <= 0x309F) return 1;
    if ((c >= 0x30A1 && c <= 0x30FF && c != 0x30FB) || (c >= 0xFF66 && c <= 0xFF9F)) return 2;
    if ((c >= 0x3400 && c < 0xA000) || c == 0x3005) return 3;
    if (c >= 0xE000 && c < 0xF900) return 6;
    if (wide(c) || c == 0x2025 || c == 0x2026 || c == 0x201D) return 4;
    return 5;
}
/* c と n の間で切ってよいか。文節の切れ目だけを答える。
 * 1 行に切れ目が一つもないときは、ゲームが幅いっぱいの所で切る（ハイフンは付けない） */
static char __cdecl h_canbreak(int lang, unsigned c, unsigned n)
{
    int a, b;
    (void)lang; c &= 0xFFFF; n &= 0xFFFF;
    if (!n || n == '\n' || n == '\r' || n == ' ') return 0;
    if (in(NOHEAD, n) || in(NOTAIL, c)) return 0;
    a = kind(c); b = kind(n);
    if (a == 4) return 1;                                  /* 句読点・閉じ括弧の後 */
    if (a == 5 || a == 6) return 0;                        /* 英数字・アイコンの後は続ける */
    if (a == 1 && b == 3 && in(L"\x304D\x308A\x3061\x307F\x3073\x304E\x3051\x3063", c)) return 0;   /* 引き上げる・取り出す などの途中（きりちみびぎけ＋漢字） */
    if (c == 0x304C && b == 1 && !in(L"\x3089\x3063\x308A\x308B\x308C\x308D\x3061\x3048\x3044\x306D\x305A\x306A\x305B\x3055\x3057\x3093", n)) return 1;   /* 助詞「が」の後（ながら・がる などは除く） */
    if (a == 1) return b != 1 || c == 0x3092;              /* ひらがなの後: 別の種類の前か「を」の後 */
    if (b == 1) return 0;                                  /* 送りがな・助詞の前 */
    return a != b;                                         /* 漢字とカタカナの境目、英数字・括弧の前 */
}
static char __cdecl h_hyphen(int lang) { (void)lang; return 0; }
void linebreak_init(void)
{
    int n1, n2;
    void *p = code_find("55 8B EC 8B 55 08 53 56 8B 75 0C 32 DB 83 FA 20 57 8B 7D 10 7D ?? 33 C0 39 04 95", &n1);
    void *q = code_find("55 8B EC 8B 45 08 83 F8 07 74 ?? 83 F8 0E 7E ?? 83 F8 11 7E ?? B0 01 5D C3 32 C0 5D C3", &n2);
#ifdef SEJP_TEST
    glog("linebreak: canbreak %p (%d) hyphen %p (%d)", p, n1, q, n2);
#endif
    if (p) MH_CreateHook(p, h_canbreak, 0);
    if (q) MH_CreateHook(q, h_hyphen, 0);
}
