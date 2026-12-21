// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AITargeting.h"

CAIThreatEvaluation::CAIThreatEvaluation(CAISoldierObject *soldier, CAIPhysics *movement, BSObject *script)
    : aiObject((CAIObject *)soldier), physics(movement), scriptObject(script) {
    count = 0;
    mostImportant = 0;
    for (int i = 0; i < 15; ++i) {
        slots[i].used = 0;
        slots[i].score = 0.0f;
    }
}
