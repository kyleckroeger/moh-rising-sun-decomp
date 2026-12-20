// AI-assisted reconstruction from GR8E69. See docs/research/ai-sight.md.
#include "AITargeting.h"

void CAITargeting::AdjustForSniperAimMode(CVector3 *point, AIFILTER_WEAPON_AIM_MODE mode) {
    switch ((int)mode) {
    case 1:
    default:
        point->z += 1.2f;
        break;
    case 2:
        point->z += 1.0f;
        break;
    }
    if (GetTarget().aiObject && ((CAIObjectInterface *)GetTarget().aiObject)->IsCrouching())
        point->z += -0.8f;
}
