// MEM_totalunused: the free bytes left in a memory class (the default class
// when flags is 0). MEMCLASS is named by the mangled symbol; it is only used
// through a pointer here.
struct MEMCLASS;

extern MEMCLASS* memclass[64];

extern "C" {
extern int mb_default;
}
int FREE_gettotalfree(MEMCLASS*, int);

// Only the observed block prefix through its size is needed here.
struct MEMBLOCK {
    unsigned short magic, flags;
    int size;
};
MEMBLOCK* FREE_findlargest(MEMCLASS*, int, int);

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
