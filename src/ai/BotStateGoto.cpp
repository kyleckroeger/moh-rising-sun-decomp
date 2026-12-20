// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

extern int g_bTeamDM;
extern float LookToSoundTime;
extern int s_bRepeatingLastAStar;

int CBotObject::BS_Goto() {
    if (!goalWalking && !(GetClock() >= campStartTime + 3.0f))
        SetMoveState((eBotMoveState)0);
    else
        SetMoveState((eBotMoveState)2);
    if (EnemyInView()) {
        SetLookTarget(enemyInView->position);
        FireAtEnemy();
    } else {
        LookAlongPath();
        if (fireBlockState == BotStateGoto && !(GetClock() >= soundTime + LookToSoundTime))
            SetLookTarget(soundPosition);
        if (objectiveType == 7 && followTarget) {
            CVector3 where(aiObject->position);
            if (!(aiObject->areaPathFinding.destination.DistanceSquaredXY(where) >= 100.0f) &&
                followTarget->enemyInView)
                SetLookTarget(followTarget->enemyInView->position);
        } else if (g_bTeamDM && (objectiveType == 3 || objectiveType == 4 || objectiveType == 5) &&
                   --thinkCountdown <= 0) {
            thinkCountdown = 30;
            if (AssistTeammate())
                return 0;
        }
    }

    if (objectiveType == 8 && --thinkCountdown <= 0 && !aiObject->areaPathFinding.walkPending) {
        thinkCountdown = 90;
        if (!CalcAStarPath(GetFollowTeammatePos(), 0)) {
            ChangeState(BotStateGoto, "Follow Teammate failed");
            return 0;
        }
    }
    if (GoalReached()) {
        if (objectiveType != 3)
            currentCampingPoint = -1;
        else
            mmgIndex = -1;
        if (objectiveType == 5)
            ChangeState(BotStateUseMMG, "Using MMG");
        else if (objectiveType == 3)
            ChangeState(BotStateCamp, "Reached camping spot");
        else
            ChangeState(BotStateGoto, "Reached Goal");
        s_bRepeatingLastAStar = 0;
        return 0;
    }
    if (s_bRepeatingLastAStar)
        return 1;
    if (eventCount) {
        ChangeState(BotStateCombat, "Hit by Bullet");
        return 0;
    }
    if (eventIndex && fireBlockState == BotStateChase && enemyInView) {
        enemyInView->position = soundPosition;
        ChangeState(BotStateChase, "Chase- Heard Sound");
        return 0;
    }
    if (EnemyInView()) {
        ChangeState(BotStateCombat, "Enemy Spotted");
        return 0;
    }
    if (objectiveType == 5 && g_BotMan.GetMMG(mmgIndex)->IsInUse()) {
        ChangeState(BotStateGoto, "Target MMG in use");
        return 0;
    }
    if (objectiveType == 3 && g_BotMan.CampingPointInUseByTeammate(this, currentCampingPoint)) {
        ChangeState(BotStateGoto, "Target Camping Point in use");
        return 0;
    }
    return 1;
}
