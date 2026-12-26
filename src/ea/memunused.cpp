// The free bytes left in a memory class (the default class when flags is 0).
#include "MemClass.h"

extern "C" int MEM_largestunused(int flags) {
    if (!flags)
        flags = mb_default;
    MEMBLOCK* block = FREE_findlargest(memclass[flags & 0x3f], 0, 0);
    return block ? block->size : 0;
}

extern "C" int MEM_totalunused(int flags) {
    if (!flags)
        flags = mb_default;
    return FREE_gettotalfree(memclass[flags & 0x3f], 0);
}
