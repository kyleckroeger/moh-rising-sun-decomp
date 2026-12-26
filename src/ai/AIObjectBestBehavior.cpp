// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Fragments of the original AIObject.cpp; member names are descriptive.
#include "AITargeting.h"

float CAIObject::GetHearingDistance() { return parameters.hearingRadius; }

float CAIObject::GetAIValueByName(const char *) { return 0.0f; }

CBehavior *CAIObject::FindBestBehavior() {
    int count;
    CBehavior **list;
    switch (highLevelState) {
    case 1: count = state1Count; list = state1Behaviors; break;
    case 2: count = state2Count; list = state2Behaviors; break;
    case 3: count = state3Count; list = state3Behaviors; break;
    case 4: count = state4Count; list = state4Behaviors; break;
    default: return 0;
    }
    float bestValue = 0.0f;
    CBehavior *best = 0;
    for (int i = 0; i < count; i++) {
        if (list[i]->enabled) {
            float value = list[i]->GetCurrentHeuristicScore();
            if (!(value <= bestValue)) {
                best = list[i];
                bestValue = value;
            }
        }
    }
    if (bestValue > 0.01f)
        return best;
    return 0;
}
