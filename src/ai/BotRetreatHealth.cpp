// AI-assisted partial GR8E69 reconstruction. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIBot.h"

extern "C" int rand();

static const float Adjustment = 0.0f;
static const float Weight = 0.5f;
static const float Scale = 0.65f;
static const float Full = 1.0f;

int CBotObject::RetreatForHealth() {
    static int RetreatChance = 32;
    const float &base = Adjustment;
    float adjustment = base;
    float ratio, threshold;
    do {
        float health = GetHealth();
        const float &weight = Weight;
        ratio = (health + adjustment * weight) / aiObject->maxHitPoints;
        const float &scale = Scale;
        const float &full = Full;
        threshold = (full - character.skills[1]) * scale;
    } while (false);
    if (!(ratio >= threshold) && (rand() & 4095) < RetreatChance)
        return 1;
    return 0;
}
#endif
