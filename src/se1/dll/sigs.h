/* tools/mksig.py が作る。手で直さない */
#pragma once
typedef struct { const char *name, *pat; int off, kind; } Sig;
enum { S_WRAP, S_HYPH, S_COUNT };
#ifdef SIGS_TABLE
static const Sig g_sigs[S_COUNT] = {
    { "WRAP", "83 ec 14 53 55 8b 6c 24 28 56 8b 74 24 24 57 33 db 55 6a 2d", 0, 0 },
    { "HYPH", "e8 ?? ?? ?? ?? 83 f8 06 74 5b a1 ?? ?? ?? ?? 8b 0d ?? ?? ?? ?? 8b 0c 88 8d 54 24 34", 8, 2 },
};
#endif
