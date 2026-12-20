// AI-assisted GR8E69 reconstruction. See docs/research/animation-allocator.md.
#include "profile.h"
#include "AnimationAllocator.h"

namespace EALA {
namespace Character {

namespace {
    // Pool sizes used by the GR8E69 constructor.
    const unsigned int primaryBytes = 112 * 1024;
    const unsigned int secondaryBytes = 32 * 1024;
}

Animation::Allocator::Allocator() : overflow(0), resetting(0) {
    EAGLAnim::Initializer::InitInternal(8, true);
    gMemoryManager = this;
    primary = CreateAnimationPool(primaryBytes);
    secondary = CreateAnimationPool(secondaryBytes);
}

void Animation::Allocator::InitAux(unsigned int) {}
void Animation::Allocator::CleanupAux() {}
unsigned int Animation::Allocator::GetMemoryPoolUsageAux() { return 0; }
unsigned int Animation::Allocator::GetFreePoolSizeAux() { return 0; }

void *Animation::Allocator::NewBlockAux(unsigned int size) {
    void *block = AllocateAnimationBlock(primary, size);
    if (!block) {
        overflow = 1;
        block = AllocateAnimationBlock(secondary, size);
        if (!block) {
            static const char name[] = "AnimationAllocator Overflow";
            block = DWI_alloc(name, size, 0);
        }
    }
    return block;
}

void Animation::Allocator::DeleteBlockAux(void *ptr) {
    bool first = AnimationPoolContains(primary, ptr);
    bool second = AnimationPoolContains(secondary, ptr);
    if (first || second) {
        if (!resetting) {
            if (first)
                FreeAnimationBlock(primary, ptr);
            if (second)
                FreeAnimationBlock(secondary, ptr);
        }
    } else {
        DWI_free(ptr);
    }
}

void *Animation::Allocator::NewBlockByIdxAux(unsigned short index) {
    return NewBlockAux(gFreeListSize[index]);
}

void Animation::Allocator::DeleteBlockByIdxAux(unsigned short, void *ptr) {
    DeleteBlockAux(ptr);
}

void Animation::Allocator::ResetPoolAux() {}

void Animation::Allocator::Reset() {
    ResetAnimationPool(primary);
    ResetAnimationPool(secondary);
    overflow = 0;
    resetting = 0;
}

} // namespace Character
} // namespace EALA
