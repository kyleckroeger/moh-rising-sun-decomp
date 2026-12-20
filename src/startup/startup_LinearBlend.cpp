// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "CharacterPool.h"
#include "PlacementNew.h"

using EALA::Character::PoolAllocator;

extern unsigned int poolSize __asm__("_49_GLOBAL_.N.source_Character_LinearBlend.cpp6Daaaa.size");
extern PoolAllocator pool __asm__("_49_GLOBAL_.N.source_Character_LinearBlend.cpp6Daaaa.g_allocator");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (&pool) PoolAllocator("Task Pool (LinearBlend)", poolSize);
    }
}

GAME_STARTUP("__nw__Q34EALA9Character11LinearBlendUi");
