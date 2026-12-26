// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "BotStateMessages.h"

static const char followFailed[] __attribute__((section(".rodata.followFailed"), aligned(4))) =
    "Follow Teammate failed";
static const char campReached[] __attribute__((section(".rodata.campReached"), aligned(4))) =
    "Reached camping spot";
static const char goalReached[] __attribute__((section(".rodata.goalReached"), aligned(4))) =
    "Reached Goal";
static const char bulletHit[] __attribute__((section(".rodata.bulletHit"), aligned(4))) =
    "Hit by Bullet";
static const char heardSound[] __attribute__((section(".rodata.heardSound"), aligned(4))) =
    "Chase- Heard Sound";
static const char enemySpotted[] __attribute__((section(".rodata.enemySpotted"), aligned(4))) =
    "Enemy Spotted";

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
            CVector3 where(aiObject->physics.position);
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
            ChangeState(BotStateGoto, (char *)followFailed);
            return 0;
        }
    }
    if (GoalReached()) {
        if (objectiveType != 3)
            currentCampingPoint = -1;
        else
            mmgIndex = -1;
        if (objectiveType == 5)
            ChangeState(BotStateUseMMG, (char *)usingMMG);
        else if (objectiveType == 3)
            ChangeState(BotStateCamp, (char *)campReached);
        else
            ChangeState(BotStateGoto, (char *)goalReached);
        s_bRepeatingLastAStar = 0;
        return 0;
    }
    if (s_bRepeatingLastAStar)
        return 1;
    if (eventCount) {
        ChangeState(BotStateCombat, (char *)bulletHit);
        return 0;
    }
    if (eventIndex && fireBlockState == BotStateChase && enemyInView) {
        enemyInView->position = soundPosition;
        ChangeState(BotStateChase, (char *)heardSound);
        return 0;
    }
    if (EnemyInView()) {
        ChangeState(BotStateCombat, (char *)enemySpotted);
        return 0;
    }
    if (objectiveType == 5 && g_BotMan.GetMMG(mmgIndex)->IsInUse()) {
        ChangeState(BotStateGoto, (char *)mmgBusy);
        return 0;
    }
    if (objectiveType == 3 && g_BotMan.CampingPointInUseByTeammate(this, currentCampingPoint)) {
        ChangeState(BotStateGoto, "Target Camping Point in use");
        return 0;
    }
    return 1;
}
