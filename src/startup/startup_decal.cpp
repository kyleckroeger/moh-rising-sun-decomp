// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
extern unsigned int g_COLOR;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        g_COLOR = 0x80808080u;
    }
}

GAME_STARTUP("__8DecalSetRQ24_STLt9allocator1Z5Decal");
