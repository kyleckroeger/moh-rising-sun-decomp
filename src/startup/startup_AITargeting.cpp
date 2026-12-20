// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include "LocationTargetInfo.h"
#include "StartupStorage.h"

typedef _STL::map<int, _LocationTargetInfo> TargetMap;

extern TargetMap g_registered_targets;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_registered_targets)) TargetMap;
    }
}

GAME_STARTUP("__12CAITargetingP10CAIPhysicsP19CAIObjectParametersP10ISceneNode");
