// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

extern int g_NumBotsCreated;
int FindCover2(int, const CVector3 &, CBotObject *, sCoverData &);

int CBotObject::AssistTeammate() {
    if (RetreatForAmmo() || RetreatForHealth())
        return 0;

    int team = ((IMovingSceneNode *)this)->GetTeam();
    CVector3 origin;
    ((ISceneNode *)this)->GetPosition(origin);
    float nearest = character.skills[3] * 50.0f;
    nearest *= nearest;
    float now = GetClock();
    CBotObject *teammate = 0;
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *other = g_BotMan.bots[i];
        if (((IMovingSceneNode *)other)->GetTeam() == team && other != this && other->enemyInView &&
            other->fireBlockState != BotStateGoto && other->fireBlockState != BotStateDead &&
            !(now >= other->enemyInView->lastSeenTime + 10.0f)) {
            CVector3 where;
            ((ISceneNode *)other)->GetPosition(where);
            float distance = origin.DistanceSquared(where);
            if (!(distance >= nearest)) {
                nearest = distance;
                teammate = other;
            }
        }
    }
    if (teammate) {
        CAreaPathNode *node = (CAreaPathNode *)teammate->GetCurrentPathNode();
        if (node && FindCover2(AIPathFinding::GetIndexByPathNode(node), teammate->enemyInView->position,
                               teammate, cover) && CalcAStarPath(cover.positions[cover.index], 0)) {
            followTarget = teammate;
            objectiveType = 7;
            return 1;
        }
    }
    return 0;
}
