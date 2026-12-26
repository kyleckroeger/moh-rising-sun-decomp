// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "GameSettings.h"
#include "CameraShake.h"

extern int g_NumPlayers;
extern int g_NumBotsCreated;

int CBotMan::InitBotAttributes() {
    int count = g_GameSettings.profile->players[0].unknown_2[0];
    if (!count)
        return 0;
    for (int i = 0; i < count; i++) {
        CBotObject *bot = bots[i];
        for (int j = 0; j < 4; j++) {
            bot->attributesA[j] = 0.0f;
            bot->attributesB[j] = 0.0f;
        }
    }
    return 1;
}

CVector3 CBotMan::CalcTeamCentre(int team) {
    CVector3 sum;
    sum.Zero();
    int count = 0;
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *bot = g_BotMan.bots[i];
        if (((IMovingSceneNode *)bot)->GetTeam() == team && bot->fireBlockState) {
            CVector3 position;
            ((ISceneNode *)bot)->GetPosition(position);
            sum += position;
            count++;
            if (bot->fireBlockState == 2 && bot->combatMode == 4)
                continue;
            // This second point contributes independently to the divisor.
            const CVector3 &point = bot->field1b60;
            if (bot->field1b60.x != 0.0f || bot->field1b60.y != 0.0f) {
                sum += point;
                count++;
            }
        }
    }
    for (int i = 0; i < g_NumPlayers; ++i) {
        CPlayerObject *player = g_scene.GetPlayer(i);
        if (player && ((IMovingSceneNode *)player)->GetTeam() == team && player->aiObject) {
            sum += player->aiObject->physics.position;
            count++;
        }
    }
    if (count)
        sum *= 1.0f / count;
    return sum;
}
