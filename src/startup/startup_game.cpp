// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern unsigned char g_MohGame[956];
extern "C" void constructMohGame(void *) __asm__("__7MohGame");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        constructMohGame(g_MohGame);
    }
}

GAME_STARTUP("__4Game");
