// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern unsigned char g_manager[36];
extern "C" void constructCGlareManager(void *) __asm__("__13CGlareManager");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        constructCGlareManager(g_manager);
    }
}
