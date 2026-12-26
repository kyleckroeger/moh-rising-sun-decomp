// EA's memory classes (memclass.cpp). MEMCLASS_create lays out a class in a block of memory: the LOW block holds the class
// record, one free block covers the rest, and an empty HIGH block ends the range.
#include "MemClass.h"
#include <stdio.h>
#include <string.h>

extern "C" int MEMCLASS_create(int index, const char* name, void* address, int size, int granularity, int alignment,
                               int tailsize, bool sentinel, bool named, bool locked) {
    char buffer[256];
    MEMBLOCK* low = (MEMBLOCK*)address;
    MEMBLOCK* block;
    MEMBLOCK* high;
    MEMCLASS* cls;
    int flags = index;

    if (sentinel)
        flags |= MB_SENTINEL;
    if (named)
        flags |= MB_NAME;
    int lowsize = tailsize + 124;
    int rounding = alignment + 47;
    block = (MEMBLOCK*)((((int)low + lowsize + rounding) & -alignment) - 16);
    int highsize = tailsize + 48;
    high = (MEMBLOCK*)((int)low + size - highsize);
    cls = (MEMCLASS*)((char*)low + 16);
    sprintf(buffer, "%s LOW", name);
    MEM_initblock(low, buffer, 108, tailsize, flags | 0x8000, 0, block);
    MEM_initblock(block, 0, (int)high - (int)block - 16, tailsize, flags, low, high);
    sprintf(buffer, "%s HIGH", name);
    MEM_initblock(high, buffer, 0, tailsize, flags | 0x8100, block, 0);
    memclass[index & 0x3f] = cls;
    MEM_fill(cls, 0, 108);
    strcpy(cls->name, name);
    cls->low = low;
    cls->high = high;
    cls->low->magic = 0x4253;
    cls->high->magic = 0x4253;
    cls->free.magic = 0x4253;
    cls->free.freenext = &cls->free;
    cls->free.freeprev = &cls->free;
    cls->free.size = 0x7fffffff;
    cls->granularity = granularity;
    cls->alignment = alignment;
    cls->tailsize = tailsize;
    cls->flags = flags;
    cls->locked = 0;
    FREE_add(cls, block);
    if (locked) {
        MUTEX_create(&cls->mutex);
        cls->locked = 1;
    }
    cls->prealloc = 0;
    cls->postalloc = 0;
    cls->prefree = 0;
    cls->postfree = 0;
    return block->size;
}

extern "C" int MEMCLASS_remove(int index) {
    MEMCLASS* cls = memclass[index & 0x3f];
    int result = 0;

    if (cls) {
        if (cls->locked)
            MUTEX_destroy(&cls->mutex);
        MEM_fill(cls, 0, 108);
        memclass[index & 0x3f] = 0;
        result = 1;
    }
    return result;
}

// AI-assisted GR8E69 reconstruction. Classes zero and one are skipped.
extern "C" int MEMCLASS_getfree() {
    int i;
    for (i = 2; i < 64; ++i)
        if (!memclass[i])
            break;
    return i;
}
