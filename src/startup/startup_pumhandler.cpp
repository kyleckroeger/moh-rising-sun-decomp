// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "StartupStorage.h"
#include "SubtitleQueue.h"

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_subtitle_queue)) dwi::list<QueuedSubtitle>;
    }
}

GAME_STARTUP("maxPopupsPerViewport");
