// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"
#include "AIBot.h"
#include "SceneNode.h"

extern int g_bTeamDM;
extern int g_NumBotsCreated;

int TeammateUsingCoverPoint(int index, CBotObject *bot) {
    int team = ((IMovingSceneNode *)bot)->GetTeam();
    if (g_bTeamDM) {
        for (int i = 0; i < g_NumBotsCreated; ++i) {
            CBotObject *other = g_BotMan.bots[i];
            if (bot != other && ((IMovingSceneNode *)other)->GetTeam() == team &&
                (other->combatMode == 1 || other->combatMode == 2) && other->cover.pathStep == index)
                return 1;
        }
    }
    return 0;
}
