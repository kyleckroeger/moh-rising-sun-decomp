// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "SceneObjects.h"
#include "ScriptTimers.h"

extern "C" float sqrtf(float);
extern "C" float atan2f(float, float);
extern float BOT_RUNSPEED, BOT_WALKSPEED, BOT_JUMPSPEED;
void MakeNoise(ISceneNode *, int, float, int);

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void AddXY(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z;
}

static inline void CrossXY(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 tmp;
    tmp.x = 0.0f;
    tmp.y = 0.0f;
    tmp.z = a.x * b.y - a.y * b.x;
    out.x = tmp.x;
    out.y = tmp.y;
    out.z = tmp.z;
}

static inline void NormalizeXY(CVector3 &v) {
    v.z = 0.0f;
    float length = sqrtf(v.LengthSquaredXY());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline float WrapYaw(float low, float turn) {
    const float high = 3.14159265f;
    if (!(turn <= high)) {
        do {
            turn -= 6.28318531f;
        } while (turn > high);
    }
    if (!(turn >= low)) {
        do {
            turn += 6.28318531f;
        } while (turn < low);
    }
    return turn;
}

void CBotObject::CalcMove(float dt) {
    static int bSplinePath = 1;
    static float AimHeight = 0.9f;
    static float AimDist = 50.0f;
    static float SpreadAngle = 0.17453294f;
    unsigned int oldMove = moveType;
    CVector3 origin = aiObject->physics.position;
    if (FollowingAStar())
        ((CAnimObjectInterface *)this)->SetMoveTarget(aiObject->locomotion.GetCurrentObjectivePosition());
    CVector3 destination = moveTarget;
    if (FollowingAStar()) {
        if (bSplinePath)
            ((CSplinePath *)splineStorage)->GetTargetPos(origin, destination);
        if (lookAlongPath)
            lookTarget = destination;
    }
    CVector3 aim;
    if (lookAlongPath) {
        CVector3 offset;
        offset.x = aiObject->physics.axes.axis1.x * AimDist;
        offset.y = aiObject->physics.axes.axis1.y * AimDist;
        offset.z = 0.0f;
        AddXY(aim, aiObject->physics.position, offset);
    } else {
        aim = lookTarget;
        aim.z += AimHeight;
    }
    aiObject->targeting.SetLastSeenTargetPosition(aim);

    CAnimObject *anim = (CAnimObject *)this;
    if (!moveState) {
        moveType = 0;
        anim->velocity.y = anim->velocity.x = 0.0f;
    } else {
        CVector3 direction, forward;
        Subtract(direction, destination, origin);
        NormalizeXY(direction);
        int avoid = AvoidGrenade(direction);
        if (avoid && FollowingAStar()) {
            avoidingGrenade = 1;
        } else if (avoidingGrenade && FollowingAStar() && !avoid) {
            avoidingGrenade = 0;
            avoidanceSide = 0;
            if (!DirectPathOK(destination))
                CalcAStarPath(aiObject->locomotion.arbitraryPosition, 0);
        }

        ((ISceneNode *)this)->GetForward(forward);
        float dot = forward.x * direction.x + forward.y * direction.y + forward.z * direction.z;
        if (!moveState)
            moveType = 0;
        else if (!(dot >= -0.7071f))
            moveType = 4;
        else if (!(dot >= 0.7071f)) {
            direction.z = 0.0f;
            CrossXY(forward, forward, direction);
            if (forward.z > 0.0f)
                moveType = 3;
            else
                moveType = 2;
        } else
            moveType = 1;
        float speed;
        if (moveState == 2 || aiObject->areaPathFinding.walkPending == 2)
            speed = BOT_RUNSPEED;
        else
            speed = BOT_WALKSPEED;
        direction *= speed;
        anim->velocity.x = direction.x;
        anim->velocity.y = direction.y;
        if (jump) {
            CSoldierObject *soldier = (CSoldierObject *)this;
            if (soldier->groundCheckPending) {
                anim->velocity.z += BOT_JUMPSPEED;
                soldier->groundCheckPending = 0;
                BSObjectTriggerEvent(scriptObject, 360, 0, 0, false);
            }
            jump = 0;
        }
    }
    if (moveState == 2)
        MakeNoise((ISceneNode *)this, 48, 0.0f, 1);

    CVector3 relative;
    Subtract(relative, lookTarget, origin);
    float turn = atan2f(-relative.x, relative.y);
    turn -= anim->yaw;
    const float maxRate = 0.05235988f;
    const float low = -3.14159265f;
    turn = WrapYaw(low, turn);
    goalWalking = __builtin_fabsf(turn) < SpreadAngle;
    turn /= dt;
    if (!(turn <= maxRate))
        turn = maxRate;
    else if (!(turn >= -maxRate))
        turn = -maxRate;
    anim->yawRate = turn;
    ((ISceneNode *)this)->GetForward(lookDirection);
    const CVector3 &velocity = anim->velocity;
    CVector3 speed;
    speed.x = velocity.x;
    speed.y = velocity.y;
    speed.z = 0.0f;
    float current = sqrtf(speed.LengthSquaredXY());
    int notify = 0;
    if (!(current > 0.1f)) {
        if (field1ee8 > 0.1f) {
            notify = 1;
            goto done;
        }
        if (current <= 0.1f)
            goto done;
    }
    if (field1ee8 <= 0.1f || (!(current <= 0.1f) && oldMove != moveType))
        notify = 1;
done:
    if (notify)
        BSObjectTriggerEvent(scriptObject, 132, 0, 0, false);
    field1ee8 = current;
}
