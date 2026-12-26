// What runs before the C library is up (MallocInit.cpp): the arena, the small-block pools and the ARAM-backed virtual memory.
// AI-assisted GR8E69 reconstruction. See docs/Memory.md.
#include "MemPool.h"
#include "LoopScreen.h"
#include <stdio.h>
#include <string.h>


extern "C" {
unsigned long ARGetBaseAddress();
void VMInit(unsigned long, unsigned long, unsigned long);
int VMAlloc(unsigned long, unsigned long);
void VMSetPageReplacementPolicy(long);
}
extern unsigned long VMStartLoc;

// Stand-in for a function that the original linker dropped. Its name is certain: the file's startup function is named after
// its first global function. Its body is a guess; the game has no other freopen.
extern "C" FILE *freopen(const char *, const char *, FILE *) {
    return 0;
}

void SetupVM() {
    const unsigned long halfAram = 8 * 1024 * 1024;
    unsigned long base = ARGetBaseAddress() + halfAram;
    unsigned long size = halfAram - ARGetBaseAddress();
    VMInit(256 * 1024, base, size);
    VMAlloc(VMStartLoc, size);
    VMSetPageReplacementPolicy(1);
}

extern "C" {
void *OSGetArenaHi();
void *OSGetArenaLo();
void OSInit();
void DVDInit();
void VIInit();
int PADInit();
int MEM_initadr(void *, int);
void *DWI_alloc(const char *, int, int);
}

MemPool g_smallPool[5];

static inline void InitPool(MemPool &pool, int width, int count) {
    // The width comes in as log2(bytes). Even the smallest element occupies one word.
    width = width <= 2 ? 1 : 1 << (width - 2);
    pool.elementWords = width;
    pool.count = count;
    pool.freeWordCount = count / 32;
    pool.memory = (char *)DWI_alloc("source/system/sys_mempool.h:39",
                                    (count * width + pool.freeWordCount) * 4, 1024);
    int length = pool.count * pool.elementWords * 4;
    pool.freeBits = (unsigned int *)(pool.memory + length);
    memset(pool.memory, 0xaa, length);
    pool.Reset();
}

extern "C" void mallocinit() {
    SetupVM();
    char *high = (char *)OSGetArenaHi();
    char *low = (char *)OSGetArenaLo();
    int size = high - low;
    OSInit();
    DVDInit();
    VIInit();
    PADInit();
    MEM_initadr(low, size);
    InitPool(g_smallPool[0], 2, 928);
    InitPool(g_smallPool[1], 3, 544);
    InitPool(g_smallPool[2], 4, 3328);
    InitPool(g_smallPool[3], 5, 3680);
    InitPool(g_smallPool[4], 6, 5088);
    CScreenEAGL::MemInit();
}
