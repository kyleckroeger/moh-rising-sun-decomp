// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
extern int g_NumBotsCreated;
extern char *g_pBots[];

void DestroyBots() {
    // Destroy in place. BotClean releases the shared allocation separately.
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        if (g_pBots[i])
            ((ISceneNode *)g_pBots[i])->~ISceneNode();
        g_pBots[i] = 0;
    }
    g_NumBotsCreated = 0;
}
