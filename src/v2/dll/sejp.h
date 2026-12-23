#pragma once
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef SEJP_TEST
void glog(const char *fmt, ...);
void test_init(void);
#else
#define glog(...) ((void)0)
#endif
extern HINSTANCE g_inst;
/* text.c */
int text_load(void);
uint8_t *text_rebuild(const char *base, const uint8_t *d, uint32_t n, uint32_t *out);
void linebreak_init(void);
uint8_t *code_find(const char *pat, int *cnt);
int test_map(const char *n, char *out);
void subopt_init(void);
void subopt_open(const char *name, int write);
int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old);
int patch_bytes(void *at, const void *d, size_t n);
