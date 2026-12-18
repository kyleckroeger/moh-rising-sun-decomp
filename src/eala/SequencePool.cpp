// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace EALA {
namespace Character {

// File-local storage in Sequence.cpp, using its original anonymous namespace symbol.
extern PoolAllocator sequencePool __asm__("_46_GLOBAL_.N.source_Character_Sequence.cppoRaaaa.g_allocator");

void *Sequence::operator new(unsigned int size) {
    return sequencePool.Alloc(size);
}

void Sequence::operator delete(void *p, unsigned int) {
    sequencePool.Free(p);
}

} // namespace Character
} // namespace EALA
