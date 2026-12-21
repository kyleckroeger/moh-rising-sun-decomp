// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "MathFun.h"

extern int g_NumBotsCreated;

int CBotObject::FollowTeammate() {
    int team = ((IMovingSceneNode *)this)->GetTeam();
    CVector3 origin;
    ((ISceneNode *)this)->GetPosition(origin);
    float skill = character.skills[3];
    float nearest;
    if (!(skill >= 1.0f)) {
        nearest = skill * 50.0f;
        nearest *= nearest;
    } else {
        nearest = 999999.0f;
    }
    float chance = skill * 0.2f + 0.8f;
    if (MathFunRandomReal(0.0f, 1.02f) > chance)
        return 0;

    CBotObject *teammate = 0;
    int others = 0;
    int followers = 0;
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *other = g_BotMan.bots[i];
        if (other == this || ((IMovingSceneNode *)other)->GetTeam() != team)
            continue;
        ++others;
        int state = other->fireBlockState;
        if (other->objectiveType == 8 && state == BotStateGoto)
            ++followers;
        if (other->stuckFrames < 10 &&
            (state == BotStateGoto || state == BotStateChase ||
             state == BotStateRetreat) && other->objectiveType != 8) {
            CVector3 where;
            ((ISceneNode *)other)->GetPosition(where);
            float distance = where.DistanceSquaredXY(origin);
            if (!(distance >= nearest) && !(distance <= 9.0f)) {
                nearest = distance;
                teammate = other;
            }
        }
    }
    if (teammate && followers < others) {
        followTarget = teammate;
        CVector3 goal;
        goal = GetFollowTeammatePos();
        if (CalcAStarPath(goal, 0)) {
            objectiveType = 8;
            thinkCountdown = 90;
            return 1;
        }
    }
    return 0;
}
