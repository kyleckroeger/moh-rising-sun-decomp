// AI-assisted reconstruction from GR8E69. See docs/research/ai-sight.md.
#include "AITargeting.h"

void CAITargeting::AdjustForBazookaAimMode(CVector3 *point, AIFILTER_WEAPON_AIM_MODE mode) {
    switch ((int)mode) {
    case 6:
    default:
        point->z += 0.5f;
        if (GetTarget().aiObject && ((CAIObjectInterface *)GetTarget().aiObject)->IsCrouching())
            point->z += -0.8f;
        break;
    case 7:
        point->z += -0.5f;
        break;
    case 8:
        point->z += 0.5f;
        point->x += 1.25f;
        point->y += 1.25f;
        break;
    }
}
