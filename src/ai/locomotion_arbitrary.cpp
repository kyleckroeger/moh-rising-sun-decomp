// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#include "AITargeting.h"

void CAILocomotion::UpdateArbitraryPoint() {
    switch (movePointType) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 11:
        return;
    case 0:
    case 1:
    case 2:
    case 8:
    case 12:
    default:
        break;
    }
    int visible = targeting->GetTarget().HasTarget() && targeting->CouldVisionSeeTarget();
    if (visible)
        arbitraryPosition = targeting->targetMotion.value;
    else if (targeting->lastSeenSet)
        targeting->GetLastSeenTargetPosition(arbitraryPosition);
    else
        movePointType = MovePointType3;
    scriptPosition->x = arbitraryPosition.x;
    scriptPosition->y = arbitraryPosition.y;
    scriptPosition->z = arbitraryPosition.z;
}
