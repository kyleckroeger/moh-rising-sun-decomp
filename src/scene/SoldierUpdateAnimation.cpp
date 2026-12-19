// Codex-assisted adaptation from Frontline src/game/Soldier_object.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#if defined(DECOMP_COMPARE)
#include "SceneObjects.h"
#include "MathFun.h"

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
        // GR8E69 advances both pairs as parallel blend, limit and rate arrays.
        struct ExpressionChannels {
            float blend[2], limit[2], rate[2];
        };
        ExpressionChannels &channels = *(ExpressionChannels *)&expression.currentBlend;
        for (int i = 0; i < 2; ++i) {
            channels.blend[i] += channels.rate[i];
            if (!(channels.blend[i] >= 0.0f)) {
                channels.blend[i] = 0.0f;
                channels.rate[i] = 0.0f;
            } else if (!(channels.blend[i] <= channels.limit[i])) {
                channels.blend[i] = channels.limit[i];
                channels.rate[i] = 0.0f;
            }
        }
    }
    blinkTimer -= dt * 0.016683351f;
    if (!(blinkTimer > 0.0f)) {
        blinkPhaseEnd[0] = blinkOpenTime;
        blinkPhaseEnd[1] = blinkOpenTime + blinkCloseTime;
        blinkPhaseEnd[2] = blinkPhaseEnd[1] + blinkHoldTime;
        float extra = anim->stateDone != 1 ? 0.0f : blinkMaxInterval;
        blinkTimer = MathFunRandomReal(blinkMinInterval, blinkMaxInterval) + blinkPhaseEnd[2] + extra;
    }
    // The target also compares the timer with the first two phase boundaries.
    // Neither comparison changes a stored result or the following jaw update.
    jaw.Update(dt);
}
#endif
