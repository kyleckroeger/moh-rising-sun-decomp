// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "PlacementNew.h"

extern "C" float cosf(float);
extern float cosCoverPointEffectiveAngle;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (&cosCoverPointEffectiveAngle) float(cosf(0.52359885f));
    }
}

GAME_STARTUP("__11CCoverPoint");
