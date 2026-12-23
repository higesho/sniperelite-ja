#pragma once
#include <windows.h>
#include <stdint.h>
#include "sigs.h"
#ifdef SEJP_TEST
void glog(const char *fmt, ...);
void test_init(void);
extern int g_en;
#else
#define glog(...) ((void)0)
#endif
extern uint32_t g_addr[S_COUNT];
extern char g_dir[MAX_PATH];                                   /* ゲーム\SniperElite_JP\ */
typedef HANDLE(WINAPI *CFA_t)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
extern CFA_t o_cfa;
int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old);
uint8_t *load_file(const char *path, DWORD *n);
int can_break(wchar_t a, wchar_t b);
const char *redirect(const char *path, char *buf);              /* text.c */
void movie_init(HMODULE exe);                                   /* movie.c */
