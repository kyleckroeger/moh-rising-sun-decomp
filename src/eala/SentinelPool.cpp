// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace EALA {
namespace Character {

// File-local storage in Sentinel.cpp, using its original anonymous namespace symbol.
extern PoolAllocator sentinelPool __asm__("_46_GLOBAL_.N.source_Character_Sentinel.cppKIaaaa.g_allocator");

void *Sentinel::operator new(unsigned int size) {
    return sentinelPool.Alloc(size);
}

void Sentinel::operator delete(void *p, unsigned int) {
    sentinelPool.Free(p);
}

} // namespace Character
} // namespace EALA
