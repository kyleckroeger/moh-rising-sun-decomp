// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#include "EAGLAnim/AnimCore.h"
namespace EAGLAnim {
void *MemoryPoolManager::NewBlockByIdxAux(unsigned short idx) {

    char *p = gFreeList[idx];
    if (p) {
        gFreeList[idx] = *reinterpret_cast<char **>(p);
    } else {
        unsigned int size = gFreeListSize[idx];
        *reinterpret_cast<char **>(gMemoryPoolFree) = 0;
        char *base = gMemoryPoolFree;
        gFreeList[idx] = base;
        gMemoryPoolFree += size;
        p = base;
        gFreeList[idx] = *reinterpret_cast<char **>(p);
    }
    return p;
}
void *MemoryPoolManager::NewBlockAux(unsigned int size) {
    // The bucket number occupies the four bytes preceding a newly carved block.
    unsigned int idx = (size >> 4) & 255;
    char *p = gSizeFreeList[idx];
    if (p) {
        gSizeFreeList[idx] = *reinterpret_cast<char **>(p);
    } else {
        *reinterpret_cast<unsigned int *>(gMemoryPoolFree) = idx;
        char *base = gMemoryPoolFree;
        gMemoryPoolFree += ((idx + 1) << 4) + 4;
        p = base + 4;
    }
    return p;
}
} // namespace EAGLAnim
