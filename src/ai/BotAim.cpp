// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

extern float g_ftAimOffsetFactor;

void CBotObject::UpdateTargetting() {
    if (!enemyInView) {
        aimOffset = 0.0f;
        return;
    }
    float now = GetClock();
    float elapsed = 0.0f;
    float period = 4.0f;
    float start;
    float newStart;
    if (enemyInView->inView) {
        start = aimStart;
        if (start != elapsed)
            goto active;
        aimStart = now;
    } else {
        if (aimStart == elapsed)
            return;
        aimStart = elapsed;
    }
    start = aimStart;
    newStart = 0.0f;
    if (start == newStart)
        return;

active:
    elapsed = now - aimStart;
    if (!(elapsed <= period)) {
        newStart = aimStart + period * 0.5f;
        aimStart = newStart;
        elapsed -= period * 0.5f;
    }
    float scale = character.aimSkill;
    if (!(scale >= 0.75f))
        scale = 0.75f;
    float offset = aimResponse.GetValue(elapsed * scale);
    aimOffset = offset * ((1.0f - character.aimSkill) * g_ftAimOffsetFactor);
}
