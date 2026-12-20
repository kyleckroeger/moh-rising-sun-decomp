// AI-assisted GR8E69 reconstruction. See docs/research/animation-allocator.md.
#include "profile.h"
#include "AnimationPool.h"

bool AnimationPoolContains(const AnimationPool *pool, void *ptr) {
    if (ptr < pool->start || ptr > pool->start + pool->capacity)
        return false;
    return true;
}
