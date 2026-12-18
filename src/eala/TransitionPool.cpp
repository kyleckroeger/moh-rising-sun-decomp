// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace EALA {
namespace Character {

// File-local storage in Transition.cpp, using its original anonymous namespace symbol.
extern PoolAllocator transitionPool __asm__("_48_GLOBAL_.N.source_Character_Transition.cppoRaaaa.g_allocator");

void *Transition::operator new(unsigned int size) {
    return transitionPool.Alloc(size);
}

void Transition::operator delete(void *p, unsigned int) {
    transitionPool.Free(p);
}

} // namespace Character
} // namespace EALA
