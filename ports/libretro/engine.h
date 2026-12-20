/* Forced include for FXI translation units only. Keep even function-local
 * statics in the resettable game state, separate from frontend callbacks. */
#ifndef __clang__
#error Makefile.libretro requires Clang for section placement
#endif
#ifdef __APPLE__
#pragma clang section data="__DATA,fxdata" bss="__DATA,fxzero"
#elif !defined(_WIN32)
#pragma clang section data="fxdata" bss="fxzero"
#endif
#include <stdlib.h>
#include <string.h>
void *fx_malloc(size_t);
void *fx_calloc(size_t, size_t);
void *fx_realloc(void *, size_t);
void fx_free(void *);
char *fx_strdup(const char *);
#define malloc fx_malloc
#define calloc fx_calloc
#define realloc fx_realloc
#define free fx_free
#define strdup fx_strdup
