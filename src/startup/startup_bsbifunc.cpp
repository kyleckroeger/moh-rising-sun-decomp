// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "ScriptSchedule.h"
#include "PopUpMessage.h"
#include "PlacementNew.h"

extern PopUpMessage g_popUpMessage;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (&g_DistanceToTargetSchedule) BSSchedule;
        new (&g_TargetSearchSchedule) BSSchedule;
        new (&g_TargetCheckSchedule) BSSchedule;
        new (&g_CorpseSearchSchedule) BSSchedule;
        new (&g_CheckObjectsInsideRangeSchedule) BSSchedule;
        new (&g_CheckObjectsOutsideRangeSchedule) BSSchedule;
        new (&g_CheckObjectsInsideAngularRangeSchedule) BSSchedule;
        new (&g_CheckObjectsOutsideAngularRangeSchedule) BSSchedule;
        new (&g_PositionSchedule) BSSchedule;
        new (&g_CheckObjectsInsideRangeSchedule_Secondary) BSSchedule;
        new (&g_CheckObjectsOutsideRangeSchedule_Secondary) BSSchedule;
        new (&g_popUpMessage) PopUpMessage;
    }
}

GAME_STARTUP("g_BIFCRCArray");
