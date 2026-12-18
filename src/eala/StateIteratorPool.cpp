// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace EALA {
namespace Character {

// File-local storage in StateIterator.cpp, using its original anonymous namespace symbol.
extern PoolAllocator stateIteratorPool __asm__("_51_GLOBAL_.N.source_Character_StateIterator.cppAPaaaa.g_allocator");

void *StateIterator::operator new(unsigned int size) {
    return stateIteratorPool.Alloc(size);
}

void StateIterator::operator delete(void *p, unsigned int) {
    stateIteratorPool.Free(p);
}

} // namespace Character
} // namespace EALA
