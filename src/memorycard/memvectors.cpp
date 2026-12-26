// AI-assisted reconstruction from GR8E69 memvectors.cpp of the memory-card library: the allocators the game hands it; see docs/research/card-tasks.md.
#include "RealmcInterfaceImp.h"
namespace Realmc {
void *DefaultSizeAlloc(const char *, int, int, int, int);
void DefaultSizeFree(void *, int);

static void *(*gpMemAlloc)(const char *, int, int, int, int) = 0;
static void (*gpMemFree)(void *) = 0;
static void *(*gpMemAllocSize)(const char *, int, int, int, int) = DefaultSizeAlloc;
static void (*gpMemFreeSize)(void *, int) = DefaultSizeFree;

void SetMemVectors(void *(*alloc)(const char *, int, int, int, int), void (*free)(void *)) {
    gpMemAlloc = alloc;
    gpMemFree = free;
}
void SetSizeMemVectors(void *(*alloc)(const char *, int, int, int, int), void (*free)(void *, int)) {
    gpMemAllocSize = alloc;
    gpMemFreeSize = free;
}
void *DefaultSizeAlloc(const char *name, int size, int a, int b, int c) {
    return gpMemAlloc(name, size, a, b, c);
}
void DefaultSizeFree(void *memory, int) { gpMemFree(memory); }
void *AllocateMem(const char *name, int size, int a, int b, int c) {
    return gpMemAlloc(name, size, a, b, c);
}
void *AllocateMemSize(const char *name, int size, int a, int b, int c) {
    return gpMemAllocSize(name, size, a, b, c);
}
void FreeMem(void *memory) { gpMemFree(memory); }
void FreeMemSize(void *memory, int size) { gpMemFreeSize(memory, size); }
} // namespace Realmc
