// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "ObjCreate.h"
#include "StartupStorage.h"

extern BSGO_Player g_BSGOPlayer;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        // Only a two-iteration loop with no observable stores survives.
        int remaining = 1;
        do {} while (remaining-- != 0);
        new (StartupStorage(g_DumpObjectContainer)) CDumpObjectContainer;
        new (StartupStorage(g_BSGOPlayer)) BSGO_Player;
        g_BSGOPlayer.sceneNode = 0;
    }
}
