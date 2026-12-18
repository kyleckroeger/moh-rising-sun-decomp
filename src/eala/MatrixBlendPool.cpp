// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace EALA {
namespace Character {

// File-local storage in MatrixBlend.cpp, using its original anonymous namespace symbol.
extern PoolAllocator matrixBlendPool __asm__("_49_GLOBAL_.N.source_Character_MatrixBlend.cppMJaaaa.g_allocator");

void *MatrixBlend::operator new(unsigned int size) {
    return matrixBlendPool.Alloc(size);
}

void MatrixBlend::operator delete(void *p, unsigned int) {
    matrixBlendPool.Free(p);
}

} // namespace Character
} // namespace EALA
