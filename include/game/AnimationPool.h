// AI-assisted GR8E69 reconstruction. See docs/research/animation-allocator.md.
#ifndef MOH_ANIMATION_POOL_H
#define MOH_ANIMATION_POOL_H
#include "AnimationAllocator.h"

struct AnimationBlock {
    enum { Allocated = 0x80000000u, SizeMask = 0x3fffffffu };
    unsigned int flagsAndSize;
    AnimationBlock *previous;
    AnimationBlock *next;
    unsigned int unknown_0c;

    unsigned int Size() const { return flagsAndSize & SizeMask; }
    void SetSize(unsigned int size) { flagsAndSize = (flagsAndSize & Allocated) | size; }
    void SetFree() { flagsAndSize &= SizeMask; }
    char *End() { return (char *)this + Size(); }
    void SetFooter() { *(AnimationBlock **)(End() - 4) = this; }
    bool Adjacent(AnimationBlock *other) {
        if (End() == (char *)other)
            return true;
        bool adjacent = other->End() == (char *)this;
        return adjacent;
    }
};

struct AnimationPool {
    int references;
    const void *vtable;
    char *start;
    unsigned int capacity;
    AnimationBlock *head;
    unsigned int unknown_14;
    unsigned int unknown_18;
    unsigned int unknown_1c;
    unsigned int requested;
    unsigned int unknown_24;
    unsigned int generation;
};

#endif
