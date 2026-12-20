// AI-assisted partial reconstruction from GR8E69. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AITargeting.h"

int CAIObject::ComputeStatusThreatValue(CAITarget *target) {
    int value;
    if (target->aiObject) {
        CAIStatus &status = target->aiObject->status;
        value = status.GetVarValue((aistatus_var)2);
        int distance = ComputeStatusExponentialDistance(target);
        int modifier = status.GetVarValue((aistatus_var)6);
        value = (value + (15 - distance) * 2) / (modifier + 3);
        if (value < 0)
            value = 0;
        else if (value > 15)
            value = 15;
    } else {
        value = 0;
    }
    return value;
}
#endif
