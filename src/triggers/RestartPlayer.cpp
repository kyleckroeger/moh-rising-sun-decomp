// AI-assisted partial reconstruction from GR8E69. See docs/TriggerObject.md.
#if defined(DECOMP_COMPARE)
#include "PlayerStartDistance.h"

#include "CameraShake.h"
#include "SceneObjects.h"

struct PlayerStartView {
    unsigned char unknown_0[0x1f10];
    int last;
};

void RestartPlayer(CPlayerObject *player, bool create, unsigned char team) {
    FindPlayerStarts();
    if (!g_bTeamDM)
        team = 0;
    else
        ++team;
    for (int i = 0; i < g_numPlayerStarts; ++i)
        g_playerDistances[i] = startDistanceLimit;
    int fallback = -1;
    for (int i = 0; i < g_numPlayerStarts; ++i) {
        int index = g_playerStartIndices[i];
        TriggerObject *start = &g_pTriggerObjects[index];
        CVector3 position;
        start->GetPosition(position);
        if (team == start->GetInt(idName)) {
            fallback = i;
            CVector3 playerPos;
            for (int j = 0; j < g_NumPlayers; ++j) {
                if (g_scene.GetPlayer(j) && g_scene.GetPlayer(j) != player) {
                    ((ISceneNode *)g_scene.GetPlayer(j))->GetPosition(playerPos);
                    CVector3 delta;
                    Difference(delta, playerPos, position);
                    if (!(Length(delta) >= g_playerDistances[i]))
                        g_playerDistances[i] = Length(delta);
                }
            }
            CVector3 botPos;
            for (int j = 0; j < g_NumBotsCreated; ++j) {
                ((ISceneNode *)g_BotMan.bots[j])->GetPosition(botPos);
                CVector3 delta(botPos);
                delta -= position;
                if (!(Length(delta) >= g_playerDistances[i]))
                    g_playerDistances[i] = Length(delta);
            }
        }
    }
    int chosen = -1;
    float best = 0.0f;
    for (int i = 0; i < g_numPlayerStarts; ++i) {
        if (!(g_playerDistances[i] <= best) && !(g_playerDistances[i] >= startDistanceLimit) && i != ((PlayerStartView *)player)->last) {
            best = g_playerDistances[i];
            chosen = i;
        }
    }
    if (chosen == -1) {
        chosen = fallback;
        DebugMsg("No valid starts found!  Using start (%d) team (%d) ... \n", chosen, team);
    }
    int trigger = g_playerStartIndices[chosen];
    TriggerObject *start = &g_pTriggerObjects[trigger];
    ((PlayerStartView *)player)->last = chosen;
    if (create) {
        CreateObject(start, 0xffff, start->GetNativeBindingType(), start->GetChildType(),
                     (void *)((IMovingSceneNode *)player)->GetPlayerIndex());
    } else {
        CMatrix transform;
        CMatrix &matrix = transform;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        start->GetMatrix(matrix);
        ((IMovingSceneNode *)player)->SetTMLocalToWorld(matrix);
    }
}
#endif
