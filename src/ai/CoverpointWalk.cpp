// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"

extern "C" float sqrtf(float);
int MathFunCloseToZero(float, float);

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float dot = a.x * b.x;
    dot += a.y * b.y;
    dot += a.z * b.z;
    return dot;
}

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

static inline float TargetDistance(const CVector3 &position, const CVector3 &goal) {
    return position.Distance(goal);
}

void CCoverpointBehavior::WalkToCoverPoint() {
    CAILocomotion &movement = aiObject->locomotion;
    if (!(g_aigAIFilterGlobalObject.time < movement.updateTime)) {
        movement.updateTime = g_aigAIFilterGlobalObject.time + 0.1f;
        CheckCoverpointUsefulness();
        if (ended) {
            BSObjectTriggerEvent(coverScript, 60, 0, 0, true);
            return;
        }
    }
    aiObject->areaPathFinding.UpdateAStarPathWalk();
    if (!coverPoint)
        return;
    float distance = TargetDistance(aiObject->physics.position, moveTarget);
    CVector3 direction;
    coverPoint->GetDirectionVector(direction);
    CVector3 forward;
    forward = aiObject->physics.axes.axis1;
    CVector3 approach;
    Subtract(approach, moveTarget, aiObject->physics.position);
    float length = sqrtf(approach.LengthSquared());
    if (length != 0.0f)
        approach *= 1.0f / length;
    if (!field54 && MathFunCloseToZero(distance - 1.5f, 0.3f)) {
        if (MathFunCloseToZero(distance - 1.5f - 0.6f, 0.3f)) {
            field54 = 1;
        } else if (!(Dot(approach, direction) <= 0.01f) && !(Dot(forward, approach) <= 0.7071f) &&
                   !(aiObject->areaPathFinding.PathDistance() >= distance * 1.25f)) {
            CVector3 end(moveTarget);
            CVector3 start(aiObject->physics.position);
            end.z += 0.5f;
            start.z += 0.5f;
            if (!CAIFilterGlobal::CheckCollisionLineToEnvironment(
                    start, end, aiObject->GetSceneNode(), 0)) {
                BSObjectTriggerEvent(aiObject->scriptObject, 55, 0, 0, true);
                aiObject->areaPathFinding.FinishPath();
                arrived = 1;
                field54 = 1;
                ForceMoveTargetUpdate();
            }
        }
    }
    if (!field58 && MathFunCloseToZero(distance - 0.8f, 0.2f)) {
        if (MathFunCloseToZero(distance - 0.8f - 0.4f, 0.2f)) {
            field58 = 1;
        } else if (!(Dot(direction, approach) <= 0.01f)) {
            BSObjectTriggerEvent(aiObject->scriptObject, 57, 0, 0, true);
            aiObject->areaPathFinding.FinishPath();
            arrived = 1;
            field58 = 1;
            ForceMoveTargetUpdate();
        }
    }
    if (!arrived && !(distance >= 0.3f) && !(Dot(approach, direction) <= 0.01f)) {
        arrived = 1;
        BSObjectTriggerEvent(aiObject->scriptObject, 54, 0, 0, true);
    }
}
