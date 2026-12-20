// AI-assisted GR8E69 reconstruction. See docs/Memory.md.
#include "MemPool.h"
#include <string.h>

void MemPool::Reset() {
    memset(freeBits, 0xff, freeWordCount * 4);
    used = 0;
}
