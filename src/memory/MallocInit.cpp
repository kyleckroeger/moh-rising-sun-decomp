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

// The width comes in as log2(bytes). Even the smallest element occupies one word.
inline void MemPool::Init(int width, int elements) {
    width = width <= 2 ? 1 : 1 << (width - 2);
    elementWords = width;
    count = elements;
    freeWordCount = elements / 32;
    memory = (char *)DWI_alloc("source/system/sys_mempool.h:39", (elements * width + freeWordCount) * 4, 1024);
    int length = count * elementWords * 4;
    freeBits = (unsigned int *)(memory + length);
    memset(memory, 0xaa, length);
    Reset();
}

// Comes after Init, which calls it out of line.
inline void MemPool::Reset() {
    memset(freeBits, 0xff, freeWordCount * 4);
    used = 0;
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
    g_smallPool[0].Init(2, 928);
    g_smallPool[1].Init(3, 544);
    g_smallPool[2].Init(4, 3328);
    g_smallPool[3].Init(5, 3680);
    g_smallPool[4].Init(6, 5088);
    CScreenEAGL::MemInit();
}
