// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace EALA {
namespace Character {

// File-local storage in Jump.cpp, using its original anonymous namespace symbol.
extern PoolAllocator jumpPool __asm__("_42_GLOBAL_.N.source_Character_Jump.cppaKaaaa.g_allocator");

void *Jump::operator new(unsigned int size) {
    return jumpPool.Alloc(size);
}

void Jump::operator delete(void *p, unsigned int) {
    jumpPool.Free(p);
}

} // namespace Character
} // namespace EALA
