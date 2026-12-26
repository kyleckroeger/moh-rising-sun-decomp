// AI-assisted reconstruction from GR8E69; see docs/Memory.md.
#include "MemStack.h"
MemStack::MemStack(int size) {
    base = (unsigned char *)DWI_alloc("source/system/sys_memstack.cpp:7", size, 1024);
    cursor = base;
    capacity = size;
}
MemStack::~MemStack() {
    delete[] base;
}

void *MemStack::Alloc(int size, int alignment) {
    unsigned char *start = cursor;
    unsigned int mask = alignment - 1;
    unsigned int end;
    if ((unsigned int)start & mask) {
        start = (unsigned char *)(((unsigned int)start & ~mask) + alignment);
        end = (unsigned int)start + size;
    } else {
        end = (unsigned int)cursor + size;
    }
    if ((int)(end - (unsigned int)base) > capacity) return 0;
    cursor = (unsigned char *)end;
    return start;
}
