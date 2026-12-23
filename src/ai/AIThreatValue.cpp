// AI-assisted partial reconstruction from GR8E69. See docs/Behaviors.md.
#include "AITargeting.h"

int CAIObject::ComputeStatusThreatValue(CAITarget *target) {
    int threat;
    if (target->aiObject) {
        CAIStatus &status = target->aiObject->status;
        int value = status.GetVarValue((aistatus_var)2);
        int distance = ComputeStatusExponentialDistance(target);
        int count = status.GetVarValue((aistatus_var)6);
        threat = value + (15 - distance) * 2;
        threat /= count + 3;
        if (threat < 0)
            threat = 0;
        else if (threat > 15)
            threat = 15;
    } else {
        threat = 0;
    }
    return threat;
}
