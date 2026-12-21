// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "GrenadeResponseLists.h"
#include "StartupStorage.h"

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_ActiveGrenades)) ActiveGrenades;
        new (StartupStorage(g_RespondingAIs)) RespondingAIs;
    }
}
