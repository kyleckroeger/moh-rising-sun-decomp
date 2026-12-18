// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace EALA {
namespace Character {

// File-local storage in Message.cpp, using its original anonymous namespace symbol.
extern PoolAllocator messagePool __asm__("_54_GLOBAL_.N._Q34EALA9Character7Message.ms_cfMaxPoseTime.g_allocator");

void *Message::operator new(unsigned int size) {
    return messagePool.Alloc(size);
}

void Message::operator delete(void *p, unsigned int) {
    messagePool.Free(p);
}

} // namespace Character
} // namespace EALA
