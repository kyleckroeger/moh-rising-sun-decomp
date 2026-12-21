// AI-assisted reconstruction from GR8E69. See docs/Targeting.md.
#include "AITargeting.h"
#include "AIFilterGlobal.h"
float MathFunRandomRealSigned(float, float);

static inline void Scale(CVector3 &out, const CVector3 &v, float t) {
    out.x = v.x * t;
    out.y = v.y * t;
    out.z = v.z * t;
}

void CAITargeting::CalculateTargetPosition() {
    aimMode = WeaponAimModeUnset;
    CAIObject *other = target.aiObject;
    CVector3 zero;
    zero.Zero();
    const float logTen = 2.302585f;
    const float twoPi = 6.2831855f;
    float decay = logTen / (parameters->value0c * (parameters->value08 * 3.0f));
    float frequency = twoPi / parameters->value08;
    float rate = frequency * frequency + decay * decay;
    float lag = decay * 2.0f;
    relativeMotion.Init(rate, lag);
    CVector3 motion;
    if (other) {
        motion = other->Physics()->displacement;
        relativeMotion.Reset(other->Physics()->displacement, zero);
    } else {
        motion.Zero();
        relativeMotion.Reset(motion, zero);
    }
    motion -= physics->displacement;

    CVector3 offset;
    offset.x = MathFunRandomRealSigned(parameters->value0c, parameters->value0c * 2.0f);
    offset.y = MathFunRandomRealSigned(parameters->value0c, parameters->value0c * 2.0f);
    offset.z = MathFunRandomRealSigned(parameters->value0c, parameters->value0c * 2.0f);
    offset *= 0.05f;
    const CVector3 &initial = offset;
    UpdatePostionOffsetMin();
    aimOffset.Init(rate, lag);
    aimOffset.Reset(initial, zero);

    decay = logTen / parameters->value08;
    targetMotion.Init(frequency * frequency + decay * decay, decay * 2.0f);
    targetMotion.Reset(target.GetPosition(), zero);
    float distance = physics->position.Distance(targetMotion.value);
    modifiedPosition = targetMotion.value;
    AdjustAimPosition(&modifiedPosition, weapon, &aimMode);
    Scale(offset, aimOffset.value, distance);
    modifiedPosition += offset;
    targetUpdateTime = g_aigAIFilterGlobalObject.time;
}
