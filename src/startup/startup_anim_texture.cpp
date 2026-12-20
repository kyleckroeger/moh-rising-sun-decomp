// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include <vector>
#include "ContainerTypes.h"
#include "StartupStorage.h"

typedef _STL::map<int, AnimShape::InitParams> InitMap;

extern InitMap ms_initMap __asm__("_9AnimShape.ms_initMap");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(ms_initMap)) InitMap;
    }
}

GAME_STARTUP("Decompress__9AnimShapei");
