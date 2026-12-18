// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace EALA {
namespace Character {

// File-local storage in Turn.cpp, using its original anonymous namespace symbol.
extern PoolAllocator turnPool __asm__("_42_GLOBAL_.N.source_Character_Turn.cpp6Paaaa.g_allocator");

void *Turn::operator new(unsigned int size) {
    return turnPool.Alloc(size);
}

void Turn::operator delete(void *p, unsigned int) {
    turnPool.Free(p);
}

} // namespace Character
} // namespace EALA
