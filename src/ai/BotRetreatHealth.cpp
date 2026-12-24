// AI-assisted partial GR8E69 reconstruction. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIBot.h"

extern "C" int rand();

static const float Adjustment = 0.0f;
static const float Weight = 0.5f;
static const float Scale = 0.65f;
static const float Full = 1.0f;

static inline int HasRetreatHealth(CBotObject *bot, float health, float adjustment) {
    float ratio, threshold;
    do {
        const float &weight = Weight;
        float maxHealth = bot->aiObject->maxHitPoints;
        float skill = bot->character.skills[1];
        ratio = (health + adjustment * weight) / maxHealth;
        const float &scale = Scale;
        const float &full = Full;
        threshold = (full - skill) * scale;
    } while (false);
    return ratio >= threshold;
}

int CBotObject::RetreatForHealth() {
    static int RetreatChance = 32;
    const float &base = Adjustment;
    float adjustment = base;
    float health = GetHealth();
    do {
        // GR8E69 tests the tracked pointer but overwrites the comparison
        // before branching. The original reason for the check is unknown.
        if (enemyInView) {
            if (HasRetreatHealth(this, health, adjustment))
                goto Stay;
        } else {
            if (HasRetreatHealth(this, health, adjustment))
                goto Stay;
        }
    } while (false);
    if ((rand() & 4095) < RetreatChance)
        return 1;
Stay:
    return 0;
}
#endif
