// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern unsigned char s_entries[4840];
extern "C" void constructSoundEntryPool(void *) __asm__("__14SoundEntryPool");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        constructSoundEntryPool(s_entries);
    }
}
