// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "EAGLLoaderMaps.h"
#include "StartupStorage.h"

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_mapByFilename)) FilenameMap;
        new (StartupStorage(g_mapByPointer)) PointerMap;
    }
}

GAME_STARTUP("Shutdown__Q24EALA10EAGLLoader");
