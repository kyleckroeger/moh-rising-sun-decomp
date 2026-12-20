// AI-assisted reconstruction from GR8E69. See docs/research/ai-sight.md.
#include "AITargeting.h"

void CAITargeting::AdjustAimPosition(CVector3 *point, int type, AIFILTER_WEAPON_AIM_MODE *mode) {
    // The separate arms preserve the target-copy temporaries in this dispatch.
    switch (type) {
    case 4:
        ChooseSniperAimMode(mode);
        AdjustForSniperAimMode(point, *mode);
        break;
    case 8:
        point->z += 1.0f;
        if (GetTarget().aiObject && ((CAIObjectInterface *)GetTarget().aiObject)->IsCrouching())
            point->z += -0.8f;
        break;
    case 5:
        point->z += 1.0f;
        if (GetTarget().aiObject && ((CAIObjectInterface *)GetTarget().aiObject)->IsCrouching())
            point->z += -0.8f;
        break;
    case 6:
        ChooseBazookaAimMode(mode);
        AdjustForBazookaAimMode(point, *mode);
        break;
    case 7:
        break;
    case 21:
        point->z += 1.2f;
        if (GetTarget().aiObject && ((CAIObjectInterface *)GetTarget().aiObject)->IsCrouching())
            point->z += 1.2f;
        break;
    case 0:
    default:
        point->z += 1.0f;
        if (GetTarget().aiObject && ((CAIObjectInterface *)GetTarget().aiObject)->IsCrouching())
            point->z += -0.8f;
        break;
    }
}
