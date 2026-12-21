// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#include "PlayerStartDistance.h"

int FindBotRespawn(CBotObject *bot, CMatrix &matrix) {
    FindPlayerStarts();
    for (int i = 0; i < g_numPlayerStarts; ++i)
        g_playerDistances[i] = startDistanceLimit;
    int team = ((IMovingSceneNode *)bot)->GetTeam();
    if (!g_bTeamDM)
        team = 0;
    else
        ++team;
    for (int i = 0; i < g_numPlayerStarts; ++i) {
        TriggerObject *start = &g_pTriggerObjects[g_playerStartIndices[i]];
        CVector3 position;
        start->GetPosition(position);
        if (team == start->GetInt(idName)) {
            CVector3 playerPos;
            for (int j = 0; j < g_NumPlayers; ++j) {
                ((ISceneNode *)g_scene.GetPlayer(j))->GetPosition(playerPos);
                CVector3 delta;
                Difference(delta, playerPos, position);
                if (!(Length(delta) >= g_playerDistances[i]))
                    g_playerDistances[i] = Length(delta);
            }
            CVector3 botPos;
            for (int j = 0; j < g_NumBotsCreated; ++j) {
                if (g_BotMan.bots[j] != bot) {
                    ((ISceneNode *)g_BotMan.bots[j])->GetPosition(botPos);
                    CVector3 delta = botPos;
                    delta -= position;
                    if (!(Length(delta) >= g_playerDistances[i]))
                        g_playerDistances[i] = Length(delta);
                }
            }
        }
    }
    float best = 0.0f;
    int chosen = -1;
    for (int i = 0; i < g_numPlayerStarts; ++i) {
        if (!(g_playerDistances[i] <= best) && !(g_playerDistances[i] >= startDistanceLimit) && i != bot->field1ec0) {
            best = g_playerDistances[i];
            chosen = i;
        }
    }
    int ok;
    if (chosen != -1) {
        DebugMsg("Spawning at start %d with closest distance %.2f \n", chosen, best);
        g_pTriggerObjects[g_playerStartIndices[chosen]].GetMatrix(matrix);
        bot->field1ec0 = chosen;
        ok = 1;
    } else {
        ok = 0;
    }
    return ok;
}
