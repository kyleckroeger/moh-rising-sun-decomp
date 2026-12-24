// AI-assisted GR8E69 reconstruction. See docs/Memory.md.
#include "MemPool.h"
#include "LoopScreen.h"
#include <string.h>

void SetupVM();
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
