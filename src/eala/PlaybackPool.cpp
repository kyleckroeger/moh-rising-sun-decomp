// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace EALA {
namespace Character {

// File-local storage in Playback.cpp, using its original anonymous namespace symbol.
extern PoolAllocator playbackPool __asm__("_46_GLOBAL_.N.source_Character_Playback.cppUHaaaa.g_allocator");

void *Playback::operator new(unsigned int size) {
    return playbackPool.Alloc(size);
}

void Playback::operator delete(void *p, unsigned int) {
    playbackPool.Free(p);
}

} // namespace Character
} // namespace EALA
