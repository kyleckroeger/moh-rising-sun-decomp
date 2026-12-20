// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include "ParticleRecipe.h"

extern float qZero[4];

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        qZero[1] = 0.0f;
        qZero[2] = 0.0f;
        qZero[3] = 0.0f;
        qZero[0] = 1.0f;
        g_meshParticleSystemList.storage = 0;
        g_meshParticleSystemList.active = 0;
        g_meshParticleSystemList.free = 0;
        g_meshParticleSystemList.capacity = 0;
        g_meshParticleSystemList.count = 0;
    }
}
