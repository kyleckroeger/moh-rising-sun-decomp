// AI-assisted reconstruction from GR8E69. See docs/Targeting.md.
#include "AITargeting.h"
#include "AIFilterGlobal.h"
extern "C" float sqrtf(float);

static inline void Scale(CVector3 &out, const CVector3 &v, float t) {
    out.x = v.x * t;
    out.y = v.y * t;
    out.z = v.z * t;
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

void CAITargeting::UpdateTargetPosition() {
    CAIObject *other = target.aiObject;
    CVector3 point;
    if (visionVisible)
        point = other->physics.position;
    else
        GetLastSeenTargetPosition(point);
    CVector3 zero;
    zero.Zero();
    CVector3 motion;
    float dt = g_aigAIFilterGlobalObject.time - targetUpdateTime;
    motion = other->physics.displacement;
    motion -= physics->displacement;
    relativeMotion.Update(motion, zero, dt);
    targetMotion.Update(point, motion, dt);

    const CVector3 &pos = point;
    float distance = physics->position.Distance(pos);
    if (aimDirty && CouldVisionSeeTarget()) {
        CVector3 offset;
        Scale(offset, relativeMotion.value, parameters->accuracyFar * 0.1f);
        CVector3 forward;
        Subtract(forward, point, physics->position);
        float length = sqrtf(forward.LengthSquared());
        if (length != 0.0f)
            forward *= 1.0f / length;
        forward *= Dot(forward, offset);
        offset -= forward;
        offset += positionOffsetMin;
        aimOffset.Update(offset, zero, dt);
    }
    if (alerted) {
        UpdatePostionOffsetMin();
        alerted = 0;
        aimDirty = 0;
    }
    modifiedPosition = targetMotion.value;
    AdjustAimPosition(&modifiedPosition, weapon, &aimMode);
    CVector3 shift;
    Scale(shift, aimOffset.value, distance);
    modifiedPosition += shift;
    targetUpdateTime = g_aigAIFilterGlobalObject.time;
}
