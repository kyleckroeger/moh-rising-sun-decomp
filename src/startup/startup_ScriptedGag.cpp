// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "ScriptedGag.h"
#include "StartupStorage.h"

extern ScriptActionMap g_NavPoints;
extern ScriptedGagMap g_mapGags;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_NavPoints)) ScriptActionMap;
        new (StartupStorage(g_mapGags)) ScriptedGagMap;
    }
}

GAME_STARTUP("RegisterNavPoint__FiP8BSObject");
