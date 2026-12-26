// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "BotArea.h"
#include "ScriptTimers.h"

extern float BOT_RUNSPEED, BOT_WALKSPEED;
void DebugMsg(const char *, ...);

struct RecoveryEvent {
    unsigned int unknown00;
    float damage;
    unsigned char unknown08[24];
};

void CBotObject::PathUpdate() {
    static int BELOW_MESH_RESPAWN = 30;
    static RecoveryEvent Info;
    static unsigned int MAX_STUCK_COUNT = 30;
    static unsigned int RECOVER_STUCK_COUNT = 60;
    static float STUCK_COUNT_JUMP = 8.0f;
    static int JumpTimer = -60;
    static int bStuckRecover = 1;

    if (fireBlockState && --field1f00 <= 0) {
        field1f00 = 15;
        if (BelowAStarCheck()) {
            if (++field1f04 > BELOW_MESH_RESPAWN) {
                DebugMsg("********************************** \n");
                DebugMsg("********************************** \n");
                DebugMsg("********************************** \n");
                DebugMsg("     RESPAWNING STUCK BOT!         \n");
                DebugMsg("********************************** \n");
                DebugMsg("********************************** \n");
                DebugMsg("********************************** \n");
                Info.damage = 100.0f;
                BSObjectTriggerEvent(scriptObject, 40, &Info, 0, false);
                field1f04 = 0;
            }
        } else if (--field1f04 < 0) {
            field1f04 = 0;
        }
    }
    if (fireBlockState == BotStateRecover)
        return;
    if (!(++freeFrames <= STUCK_COUNT_JUMP - 1.0f))
        stuckFrames = 0;

    CAILocomotion &locomotion = aiObject->locomotion;
    if (locomotion.walkType == PathWalkTypeAStar && moveState) {
        CVector3 position(aiObject->physics.position);
        CVector3 goal(locomotion.GetCurrentObjectivePosition());
        float distance = position.DistanceXY(goal);
        float change = lastObjectiveDistance - distance;
        if (!(change >= BOT_WALKSPEED * 0.5f) && !(change <= -BOT_RUNSPEED)) {
            if (!(stuckFrames <= STUCK_COUNT_JUMP) && !recoveryCountdown)
                Jump();
            ++stuckFrames;
            freeFrames = 0;
        }
        lastObjectiveDistance = distance;
    } else {
        lastObjectiveDistance = 999999.0f;
    }

    CAIObject *actor = aiObject;
    CAIAreaPathFinding &path = actor->areaPathFinding;
    if (actor->areaPathFinding.walkPending) {
        JumpData *link = path.pendingJump;
        if (actor->areaPathFinding.walkPending == 1) {
            aiObject->locomotion.objectivePosition = link->StartPoint();
            if (!(aiObject->physics.position.DistanceSquaredXY(link->StartPoint()) > 0.25f)) {
                actor->areaPathFinding.walkPending = JumpTimer;
                aiObject->locomotion.objectivePosition = link->JumpPoint();
                Jump();
            }
        } else if (actor->areaPathFinding.walkPending < 0) {
            if (!(aiObject->physics.position.DistanceSquaredXY(link->JumpPoint()) > 0.25f))
                actor->areaPathFinding.walkPending = 0;
            else if (++actor->areaPathFinding.walkPending == 0)
                ChangeState(BotStateGoto, "Jump failed!");
        }
    }
    if (stuckFrames > MAX_STUCK_COUNT && !freeFrames) {
        DebugMsg("Bot %d is stuck!\n", botId);
        DebugMsg("Last A* from ( %.2f, %.2f, %.2f ) to ( %.2f, %.2f, %.2f )\n",
                 repeatStart.x, repeatStart.y, repeatStart.z, repeatGoal.x, repeatGoal.y, repeatGoal.z);
        if (stuckFrames > RECOVER_STUCK_COUNT)
            ChangeState(BotStateRecover, "Attempting Recovery");
        else if (bStuckRecover) {
            SetMoveState((eBotMoveState)2);
            SetNewObjectivePos();
            fireBlockState = BotStateGoto;
        }
    }
    if (recoveryCountdown)
        --recoveryCountdown;
}
