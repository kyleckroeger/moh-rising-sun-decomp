// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
// Same five-word pool initialization as g_meshParticleSystemList.
struct ParticlePoolView {
    void *storage, *active, *free;
    int capacity, count;
    void reset() {
        storage = 0;
        active = 0;
        free = 0;
        capacity = 0;
        count = 0;
    }
};
extern ParticlePoolView g_eaglParticleSystemOurList, g_eaglParticleSystemEaglList;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        g_eaglParticleSystemOurList.reset();
        g_eaglParticleSystemEaglList.reset();
    }
}

GAME_STARTUP("AllocModel__18EaglParticleSystem");
