// AI-assisted GR8E69 reconstruction. See docs/research/animation-allocator.md.
#include "profile.h"
#include "AnimationPool.h"

void ResetAnimationPool(AnimationPool *pool) {
    pool->head = (AnimationBlock *)pool->start;
    pool->head->SetSize(pool->capacity);
    pool->head->SetFree();
    pool->head->previous = 0;
    pool->head->next = 0;
    *(AnimationBlock **)(pool->start + pool->capacity - 4) = (AnimationBlock *)pool->start;
    ++pool->generation;
}
