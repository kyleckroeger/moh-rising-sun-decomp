// Inline wrappers over the C library for the FEng sources. The original calls memcpy, memset and
// strcpy as plain functions through untyped pointers, which these reproduce; the names are inferred.
#ifndef GAME_FENG_MEMORY_H
#define GAME_FENG_MEMORY_H
#include <string.h>
static inline void FECopyMemory(void *to, const void *from, unsigned long size) { memcpy(to, from, size); }
static inline void FEClearMemory(void *to, unsigned long size) { memset(to, 0, size); }
static inline void FECopyName(char *to, const char *from) { strcpy(to, from); }
#endif
