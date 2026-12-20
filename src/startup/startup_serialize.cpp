// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern unsigned char g_serializeMem[1];
extern "C" void resetMemoryManager(void *) __asm__("reset__20Serialize_MemManager");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        resetMemoryManager(g_serializeMem);
    }
}
