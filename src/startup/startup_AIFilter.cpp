// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern unsigned char g_aigAIFilterGlobalObject[20];
extern "C" void constructCAIFilterGlobal(void *) __asm__("__15CAIFilterGlobal");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        constructCAIFilterGlobal(g_aigAIFilterGlobalObject);
    }
}
