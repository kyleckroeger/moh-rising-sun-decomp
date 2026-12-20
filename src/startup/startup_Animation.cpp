// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern float MAX_PLAYBACK_RATE;
extern float playbackRate __asm__("_Q34EALA9Character9Animation.ms_fPlaybackRate");
extern void *g_hLoader;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        playbackRate = MAX_PLAYBACK_RATE;
        g_hLoader = 0;
    }
}

GAME_STARTUP("Shutdown__Q34EALA9Character9Animation");
