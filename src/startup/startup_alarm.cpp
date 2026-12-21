// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "AlarmList.h"
#include "StartupStorage.h"

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_alarms)) AlarmList;
    }
}

GAME_STARTUP("BIFunc_RegisterAlarm__FPPiPv");
