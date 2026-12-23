/* 字幕の設定。英語版は初期値がオフで、そのままでは台詞の訳が出ない。
 * プロファイルがまだ無いか、日本語化を入れる前のもの（DLL を置いた時刻より古い）なら、メニューに入るときに一度だけオンにする。
 * その後に利用者がオフにすれば、そのまま保たれる。設定の置き場所は中身で探し、データだけを書く
 * （初期値を決める関数は、ゲームが改変を検査しているので書き換えない）。 */
#include "sejp.h"
static uint8_t *g_opt; static int g_force = 1;
static uint8_t *find_opt(void)
{
    static const WCHAR name[] = L"Frontend.Options.Game.Subtitles";
    uint8_t *base = (uint8_t *)GetModuleHandleA(0), *p, *e, *str = 0, *var = 0, *opt = 0; int s, n = 0;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_SECTION_HEADER *sh = IMAGE_FIRST_SECTION(nt);
    uint8_t *hi = base + nt->OptionalHeader.SizeOfImage;
    for (s = 0; s < nt->FileHeader.NumberOfSections; s++) {
        if (sh[s].Characteristics & (IMAGE_SCN_MEM_EXECUTE | IMAGE_SCN_MEM_WRITE) || !(sh[s].Characteristics & IMAGE_SCN_MEM_READ) || sh[s].Misc.VirtualSize < sizeof name) continue;
        p = base + sh[s].VirtualAddress; e = p + sh[s].Misc.VirtualSize - sizeof name;
        for (; p <= e; p += 2) if (*(WCHAR *)p == L'F' && !memcmp(p, name, sizeof name)) { str = p; n++; }
    }
    if (n != 1) return 0;
    /* 設定画面の写し: push 変数 / push 名前 */
    for (n = 0, s = 0; s < nt->FileHeader.NumberOfSections; s++) {
        if (!(sh[s].Characteristics & IMAGE_SCN_MEM_EXECUTE) || sh[s].Misc.VirtualSize < 32) continue;
        p = base + sh[s].VirtualAddress; e = p + sh[s].Misc.VirtualSize - 20;
        for (; p <= e; p++) if (p[0] == 0x68 && p[5] == 0x68 && *(uint8_t **)(p + 6) == str) { var = *(uint8_t **)(p + 1); n++; }
    }
    if (n != 1) return 0;
    /* 本体から写しへ写す所: mov ecx,数 / mov esi,本体 / mov edi,写し / rep movsd */
    for (n = 0, s = 0; s < nt->FileHeader.NumberOfSections; s++) {
        if (!(sh[s].Characteristics & IMAGE_SCN_MEM_EXECUTE) || sh[s].Misc.VirtualSize < 32) continue;
        p = base + sh[s].VirtualAddress; e = p + sh[s].Misc.VirtualSize - 20;
        for (; p <= e; p++) if (p[0] == 0xB9 && p[5] == 0xBE && p[10] == 0xBF && p[15] == 0xF3 && p[16] == 0xA5) {
            uint32_t len = *(uint32_t *)(p + 1) * 4; uint8_t *src = *(uint8_t **)(p + 6), *dst = *(uint8_t **)(p + 11);
            if (len < 0x10000 && var >= dst && var < dst + len) { opt = src + (var - dst); n++; }
        }
    }
    return n == 1 && opt > base && opt < hi ? opt : 0;
}
void subopt_init(void)
{
    g_opt = find_opt();
#ifdef SEJP_TEST
    glog("subtitle option %p", g_opt);
#endif
}
/* ファイルが開かれるたびに呼ばれる */
void subopt_open(const char *name, int write)
{
    size_t n = strlen(name);
    if (!g_opt || write) return;
    if (n > 4 && !_stricmp(name + n - 4, ".prf")) {
        WIN32_FILE_ATTRIBUTE_DATA a, b; char dll[MAX_PATH];
        if (GetModuleFileNameA(g_inst, dll, MAX_PATH) && GetFileAttributesExA(dll, GetFileExInfoStandard, &a) && GetFileAttributesExA(name, GetFileExInfoStandard, &b))
            g_force = CompareFileTime(&b.ftLastWriteTime, &a.ftCreationTime) < 0;
        return;
    }
    if (g_force && strstr(name, "StreamingSounds.asr")) {  /* メニューの音楽。プロファイルはもう読まれている */
        g_force = 0;
#ifdef SEJP_TEST
        glog("subtitle was %d -> 1", *g_opt);
#endif
        *g_opt = 1;
    }
}
