// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "FEMinList.h"
#include "PlacementNew.h"

extern FEMinList nodePool __asm__("_17FEMessageResponse.NodePool");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (&nodePool) FEMinList;
    }
}

GAME_STARTUP("_._10FEResponse");
