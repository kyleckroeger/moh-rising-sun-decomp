// AI-assisted GR8E69 reconstruction. See docs/Memory.md.
#include "MemStack.h"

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
