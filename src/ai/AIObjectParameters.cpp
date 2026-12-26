// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original AIObject.cpp. Member names are inferred.
#include "AIAim.h"

CAIObjectParameters::CAIObjectParameters() {
    reactionDelay = 0.4f;
    accuracyNear = 0.0872664749622345f;
    trackingDelay = 2.0f;
    accuracyFar = 2.0f;
    hearingRadius = 20.0f;
}

CAIObjectParameters::~CAIObjectParameters() {}
