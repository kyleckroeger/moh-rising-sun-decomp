// AI-assisted GR8E69 reconstruction. See docs/research/animation-allocator.md.
#include "profile.h"
#include "AnimationAllocator.h"

inline EAGLAnim::MemoryPoolManager::~MemoryPoolManager() {}
inline EALA::Character::Animation::Allocator::~Allocator() {}

namespace EALA {
namespace Character {

void Animation::Init() {
    static Allocator a;
    g_pAllocator = &a;
}

void Animation::Update() {
    if (g_pAllocator->overflow) {
        g_pAllocator->resetting = 1;
        DecacheAll();
        g_pAllocator->Reset();
        EncacheAll();
    }
}

} // namespace Character
} // namespace EALA
