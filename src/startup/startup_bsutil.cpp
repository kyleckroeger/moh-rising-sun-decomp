// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        // Only the fixed trip count survives. The loop has no observable stores.
        for (int i = 0; i < 4; ++i) {}
    }
}

GAME_STARTUP("ComputeElementSize__35BSUtilObjectInstanceMemoryAllocatorii");
