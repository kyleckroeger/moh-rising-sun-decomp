// The free list of a memory class (memlist.cpp): a circular list in address order, with the class's 'BS' block (size
// 0x7fffffff) as head and tail.
#include "MemClass.h"

MEMBLOCK* FREE_find(MEMCLASS* cls, int size, int fromtop) {
    MEMFREEBLOCK* block = &cls->free;

    if (!fromtop) {
        do
            block = block->freenext;
        while (size > block->size);
    } else {
        do
            block = block->freeprev;
        while (size > block->size);
    }
    if (block->magic != 0x4253)
        return block;
    return 0;
}

MEMBLOCK* FREE_findlargest(MEMCLASS* cls, int size, int fromtop) {
    MEMFREEBLOCK* block = &cls->free;
    MEMFREEBLOCK* largest = 0;

    size--;
    if (size < 0)
        size = 0;
    if (!fromtop) {
        for (block = block->freenext;; block = block->freenext) {
            if (block->size - 16 > size) {
                if (block->magic == 0x4253)
                    break;
                largest = block;
                size = largest->size - 16;
            }
        }
    } else {
        for (block = block->freeprev;; block = block->freeprev) {
            if (block->size - 16 > size) {
                if (block->magic == 0x4253)
                    break;
                largest = block;
                size = largest->size - 16;
            }
        }
    }
    return largest;
}

int FREE_gettotalfree(MEMCLASS* cls, int fromtop) {
    MEMFREEBLOCK* block = &cls->free;
    int total = 0;

    if (!fromtop) {
        block = block->freenext;
        while (block->magic != 0x4253) {
            total += block->size - 16;
            block = block->freenext;
        }
    } else {
        block = block->freeprev;
        while (block->magic != 0x4253) {
            total += block->size - 16;
            block = block->freeprev;
        }
    }
    return total;
}

void FREE_add(MEMCLASS* cls, MEMBLOCK* added) {
    MEMFREEBLOCK* block = (MEMFREEBLOCK*)added;
    MEMFREEBLOCK* next = &cls->free;
    MEMFREEBLOCK* prev = next;
    int size = (char*)block->next - (char*)block;

    if ((unsigned int)block > (unsigned int)((char*)next->freenext + ((char*)next->freeprev - (char*)next->freenext) / 2)) {
        do
            prev = prev->freeprev;
        while (block < prev);
        next = prev->freenext;
    } else {
        do
            next = next->freenext;
        while (block > next);
        prev = next->freeprev;
    }
    block->freenext = next;
    block->freeprev = prev;
    block->size = size;
    prev->freenext = block;
    next->freeprev = block;
    block->flags |= MB_FREE;
    block->magic = 0x4246;
}

void FREE_remove(MEMBLOCK* taken) {
    MEMFREEBLOCK* block = (MEMFREEBLOCK*)taken;
    MEMFREEBLOCK* prev = block->freeprev;
    MEMFREEBLOCK* next = block->freenext;

    prev->freenext = next;
    next->freeprev = prev;
    block->flags &= ~0x4000;
    block->magic = 0x424f;
}
