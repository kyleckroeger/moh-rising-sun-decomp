// AI-assisted GR8E69 reconstruction. See docs/research/animation-allocator.md.
#include "profile.h"
#include "AnimationPool.h"

#if defined(DECOMP_COMPARE)
void *AllocateAnimationBlock(AnimationPool *pool, unsigned int size) {
    size += sizeof(AnimationBlock) + sizeof(AnimationBlock *);
    unsigned int remainder = size & 15;
    if (remainder)
        size += 16 - remainder;
    for (AnimationBlock *p = pool->head; p; p = p->next) {
        if (p->Size() < size)
            continue;
        unsigned int spare = p->Size() - size;
        if (spare >= 32) {
            AnimationBlock *block = (AnimationBlock *)((char *)p + spare);
            block->flagsAndSize = size | AnimationBlock::Allocated;
            *(AnimationBlock **)((char *)block + size - 4) = block;
            p->SetSize(p->Size() - size);
            *(AnimationBlock **)((char *)block - 4) = p;
            return block + 1;
        }
        if (p->previous)
            p->previous->next = p->next;
        if (p->next)
            p->next->previous = p->previous;
        if (pool->head == p)
            pool->head = p->next;
        p->flagsAndSize |= AnimationBlock::Allocated;
        return p + 1;
    }
    return 0;
}
#endif
