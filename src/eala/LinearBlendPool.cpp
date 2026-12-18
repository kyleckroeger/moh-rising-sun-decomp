// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace EALA {
namespace Character {

// File-local storage in LinearBlend.cpp, using its original anonymous namespace symbol.
extern PoolAllocator linearBlendPool __asm__("_49_GLOBAL_.N.source_Character_LinearBlend.cpp6Daaaa.g_allocator");

void *LinearBlend::operator new(unsigned int size) {
    return linearBlendPool.Alloc(size);
}

void LinearBlend::operator delete(void *p, unsigned int) {
    linearBlendPool.Free(p);
}

} // namespace Character
} // namespace EALA
