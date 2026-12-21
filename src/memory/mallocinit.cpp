// AI-assisted GR8E69 reconstruction. See docs/Memory.md.
#if defined(DECOMP_COMPARE)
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
void MEM_initadr(void *, int);
void *DWI_alloc(const char *, int, int);
}

MemPool g_smallPool[5];

static inline void InitPool(MemPool &pool, int count, int words) {
    pool.elementWords = words;
    pool.count = count;
    pool.freeWordCount = count / 32;
    pool.memory = (char *)DWI_alloc("source/system/sys_mempool.h:39",
                                    (count * words + pool.freeWordCount) * 4, 1024);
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
    InitPool(g_smallPool[0], 928, 1);
    InitPool(g_smallPool[1], 544, 2);
    InitPool(g_smallPool[2], 3328, 4);
    InitPool(g_smallPool[3], 3680, 8);
    InitPool(g_smallPool[4], 5088, 16);
    CScreenEAGL::MemInit();
}
#endif
