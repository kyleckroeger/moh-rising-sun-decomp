// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "ScriptTimers.h"

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

void CBotObject::BS_Enter_Recover() {
    StopAStar();
    aiObject->areaPathFinding.walkPending = 0;
    SetMoveState((eBotMoveState)2);
    ((ISceneNode *)this)->GetPosition(recoveryPosition);
    freeFrames = 0;
    stuckFrames = 0;
    CVector3 forward;
    ((ISceneNode *)this)->GetForward(forward);
    Add(moveTarget, recoveryPosition, forward);
    if (!aiObject->areaPathFinding.onNetwork)
        recoveryNode = 0;
    else
        recoveryNode = GetCurrentPathNode();
}

extern float BOT_RUNSPEED;

struct RecoveryEvent {
    unsigned int unknown00;
    float damage;
    unsigned char unknown08[24];
};

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

int CBotObject::BS_Recover() {
    static float MIN_FREE_COUNT = 15.0f;
    static unsigned int DEATH_COUNT = 150;
    static RecoveryEvent Info;
    static float ROT_STEP = 0.1f;
    ++stuckFrames;
    if (recoveryCountdown) {
        --recoveryCountdown;
        stuckFrames = 0;
    }
    if (stuckFrames > DEATH_COUNT) {
        Info.damage = 100.0f;
        BSObjectTriggerEvent(scriptObject, 40, &Info, 0, false);
        return 0;
    }
    CVector3 position(aiObject->physics.position);
    CVector3 forward;
    ((ISceneNode *)this)->GetForward(forward);
    if (!(position.DistanceXY(recoveryPosition) >= BOT_RUNSPEED * 0.75f)) {
        forward.RotateAboutZ(ROT_STEP);
        Subtract(moveTarget, position, forward);
        Add(lookTarget, position, forward);
    } else {
        ++freeFrames;
        Subtract(moveTarget, position, forward);
        Add(lookTarget, position, forward);
        if (aiObject->areaPathFinding.onNetwork &&
            (!recoveryNode || (recoveryCountdown && freeFrames > MIN_FREE_COUNT) ||
             GetCurrentPathNode() != recoveryNode)) {
            ChangeState((eBotState)1, "Recovered");
            return 0;
        }
    }
    lookAlongPath = 1;
    recoveryPosition = position;
    return 1;
}
