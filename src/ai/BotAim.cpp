// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIBot.h"

extern float g_ftAimOffsetFactor;

void CBotObject::UpdateTargetting() {
    if (!enemyInView) {
        aimOffset = 0.0f;
        return;
    }
    float now = GetClock();
    float period = 4.0f;
    if (enemyInView->inView) {
        if (aimStart == 0.0f)
            aimStart = now;
    } else if (aimStart != 0.0f)
        aimStart = 0.0f;
    if (aimStart != 0.0f) {
        float elapsed = now - aimStart;
        if (!(elapsed <= period)) {
            aimStart += period * 0.5f;
            elapsed -= period * 0.5f;
        }
        float scale = character.aimSkill;
        if (!(scale >= 0.75f))
            scale = 0.75f;
        float offset = aimResponse.GetValue(elapsed * scale);
        aimOffset = offset * ((1.0f - character.aimSkill) * g_ftAimOffsetFactor);
    }
}
#endif
