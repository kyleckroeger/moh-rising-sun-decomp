// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include "StartupStorage.h"

class CParticleDef;
typedef _STL::map<unsigned int, CParticleDef *> ParticleDefs;
extern ParticleDefs g_particleDefs;
extern unsigned char s_singleton;
extern "C" void constructManager(void *) __asm__("__10CPSManager");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        constructManager(&s_singleton);
        new (StartupStorage(g_particleDefs)) ParticleDefs;
    }
}

GAME_STARTUP("g_particleTimers");
