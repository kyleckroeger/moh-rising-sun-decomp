// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "PlacementNew.h"
#include "FEHash.h"

extern unsigned int uARROW_UP;
extern unsigned int uARROW_DOWN;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (&uARROW_UP) unsigned int(FEHashUpper("UpArrow"));
        new (&uARROW_DOWN) unsigned int(FEHashUpper("DownArrow"));
    }
}

GAME_STARTUP("__18HandlerSaveProfile");
