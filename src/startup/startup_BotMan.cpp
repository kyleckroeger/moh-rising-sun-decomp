// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "AIBot.h"
#include "ObjCreateSoldier.h"
#include "StartupStorage.h"

extern template class WeakPtr<CSoldierObject, 8>;
// Group the seven slots for placement construction without an array cookie.
struct BotScripts {
    BSGO_Soldier items[7];
    BotScripts() {}
};
extern BotScripts g_BotScript;
typedef char BotScriptSize[sizeof(g_BotScript) == 1876 ? 1 : -1];

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_BotMan)) CBotMan;
        new (StartupStorage(g_BotScript)) BotScripts;
    }
}

GAME_STARTUP("g_NumBotsCreated");
