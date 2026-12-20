// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern unsigned char g_Objectives[212];
extern "C" void constructCPlayerObjectives(void *) __asm__("__17CPlayerObjectives");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        constructCPlayerObjectives(g_Objectives);
    }
}

GAME_STARTUP("__17CPlayerObjectives");
