// AI-assisted partial GR8E69 reconstruction. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIBot.h"

extern "C" int rand();

int CBotObject::RetreatForHealth() {
    static int RetreatChance = 32;
    // The original adds zero times 0.5 to health. Its enemy pointer
    // comparison has no branch and is overwritten by the ratio comparison.
    const float scale = 0.65f;
    const float full = 1.0f;
    float ratio = GetHealth() / aiObject->maxHitPoints;
    float threshold = scale * (full - character.skills[1]);
    if (!(ratio >= threshold) && (rand() & 4095) < RetreatChance)
        return 1;
    return 0;
}
#endif
