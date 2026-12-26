// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AIBot.h"

extern "C" int rand();

static const float Adjustment = 0.0f;
static const float Weight = 0.5f;
static const float Scale = 0.65f;
static const float Full = 1.0f;

static inline bool HasEnoughHealth(const CBotObject *bot, float health, float adjustment) {
    const float &weight = Weight;
    float maxHealth = ((CAISoldierObject *)bot->aiObject)->maxHealth;
    float skill = bot->character.skills[1];
    float ratio = (health + adjustment * weight) / maxHealth;
    const float &scale = Scale;
    const float &full = Full;
    float threshold = (full - skill) * scale;
    return ratio >= threshold;
}

int CBotObject::RetreatForHealth() {
    static int RetreatChance = 32;
    const float &base = Adjustment;
    float adjustment = base;
    float health = GetHealth();

    // GR8E69 compares the current enemy pointer but overwrites the result
    // before branching. Both paths therefore test the same health ratio.
    // The null terminator influences register allocation and emits no store.
    const EnemyInfo *const tracked[] = { enemyInView, 0 };
    if (tracked[0]) {
        if (HasEnoughHealth(this, health, adjustment))
            goto Stay;
    } else if (HasEnoughHealth(this, health, adjustment)) {
        goto Stay;
    }
    if ((rand() & 4095) < RetreatChance)
        return 1;
Stay:
    return 0;
}
