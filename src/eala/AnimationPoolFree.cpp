// AI-assisted GR8E69 reconstruction. See docs/research/animation-allocator.md.
#include "profile.h"
#include "AnimationPool.h"

#if defined(DECOMP_COMPARE)
void FreeAnimationBlock(AnimationPool *pool, void *ptr) {
    if (!AnimationPoolContains(pool, ptr))
        return;

    AnimationBlock *block = (AnimationBlock *)((char *)ptr - 16);
    block->SetFree();
    AnimationBlock *cursor = block;
    while ((char *)cursor > pool->start) {
        AnimationBlock *before = *(AnimationBlock **)((char *)cursor - 4);
        if (!(before->flagsAndSize & AnimationBlock::Allocated)) {
            block->previous = before;
            block->next = before->next;
            if (before->next)
                before->next->previous = block;
            before->next = block;
            break;
        }
        cursor = before;
    }
    if ((char *)cursor == pool->start) {
        if (pool->head)
            pool->head->previous = block;
        block->previous = 0;
        block->next = pool->head;
        pool->head = block;
    }
    while (block->previous) {
        if (!block->previous->Adjacent(block))
            break;
        block->previous->SetSize(block->previous->Size() + block->Size());
        block->previous->next = block->next;
        if (block->next)
            block->next->previous = block->previous;
        block = block->previous;
        block->SetFooter();
    }
    while (block->next) {
        if (!block->Adjacent(block->next))
            break;
        block->SetSize(block->Size() + block->next->Size());
        if (block->next->next)
            block->next->next->previous = block;
        block->next = block->next->next;
        block->SetFooter();
    }
}
#endif
