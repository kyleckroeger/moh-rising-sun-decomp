// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "PlacementNew.h"

extern "C" int atoi(const char *);
extern int playerProfileVersion __asm__("_14SPlayerProfile.VERSION");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (&playerProfileVersion) int(atoi("411"));
    }
}

GAME_STARTUP("emptyString");
