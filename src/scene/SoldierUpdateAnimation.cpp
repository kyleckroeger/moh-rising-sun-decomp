// Codex-assisted adaptation from Frontline src/game/Soldier_object.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#if defined(DECOMP_COMPARE)
#include "SceneObjects.h"
#include "MathFun.h"

// Inferred helper: advance one blend channel and stop it at zero or at its limit.
static inline void AdvanceBlend(float *weight, float *rate, const float &limit, int i) {
    weight[i] += rate[i];
    if (weight[i] < 0.0f) {
        weight[i] = 0.0f;
        rate[i] = 0.0f;
    } else if (weight[i] > limit) {
        weight[i] = limit;
        rate[i] = 0.0f;
    }
}
void CSoldierObject::UpdateAnimation(float dt) {
    CAnimObject *anim = (CAnimObject *)this;
    anim->UpdateAnimation(dt);
    if (faceAnimationPending)
        faceAnimationPending = 0;
    if (expression.current >= 0) {
        if (expression.currentBlend == 0.0f && expression.pending >= 0) {
            expression.current = expression.pending;
            expression.currentBlend = expression.pendingBlend;
            expression.currentRate = 0.0f;
            expression.currentTime = expression.pendingTime;
            expression.pending = -1;
        }
        for (int i = 0; i < 2; ++i)
            AdvanceBlend(&expression.currentBlend, &expression.currentRate, (&expression.currentTime)[i], i);
    }
    blinkTimer -= dt * 0.016683351f;
    if (blinkTimer <= 0.0f) {
        blinkPhaseEnd[0] = blinkOpenTime;
        blinkPhaseEnd[1] = blinkOpenTime + blinkCloseTime;
        blinkPhaseEnd[2] = blinkPhaseEnd[1] + blinkHoldTime;
        float extra;
        if (anim->stateDone != 1)
            extra = 0.0f;
        else
            extra = blinkMaxInterval;
        blinkTimer = MathFunRandomReal(blinkMinInterval, blinkMaxInterval) + blinkPhaseEnd[2] + extra;
    }
    // The eyelid weight Frontline applies to the head is still computed here, but nothing reads it.
    float blink = 0.0f;
    if (blinkTimer >= blinkPhaseEnd[0] && blinkTimer <= blinkPhaseEnd[1])
        blink = 1.0f;
    else if (blinkTimer > blinkPhaseEnd[1] && blinkTimer < blinkPhaseEnd[2])
        blink = 1.0f - (blinkTimer - blinkPhaseEnd[1]) / (blinkPhaseEnd[2] - blinkPhaseEnd[1]);
    else if (blinkTimer < blinkPhaseEnd[0])
        blink = blinkTimer / blinkPhaseEnd[0];
    jaw.Update(dt);
}
#endif
