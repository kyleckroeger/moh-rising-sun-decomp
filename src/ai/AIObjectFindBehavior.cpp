// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Fragments of the original AIObject.cpp; member names are descriptive.
#include "AITargeting.h"
#include "SceneNode.h"
#include <stdio.h>

extern CBehavior *FindMatchingBehaviorFromList(CBehavior **, int, EBehaviorType);
extern void DebugMsg(const char *, ...);

CBehavior *FindMatchingBehaviorFromListByCRC(CBehavior **list, int count, int crc) {
    CBehavior *found = 0;
    for (int i = 0; i < count; i++) {
        if (list[i]->GetCRC() == crc) {
            found = list[i];
            break;
        }
    }
    return found;
}

CBehavior *CAIObject::FindMatchingBehviorFromCurrentState(EBehaviorType type) {
    int count;
    CBehavior **list;
    switch (highLevelState) {
    case 1: count = state1Count; list = state1Behaviors; break;
    case 2: count = state2Count; list = state2Behaviors; break;
    case 3: count = state3Count; list = state3Behaviors; break;
    case 4: count = state4Count; list = state4Behaviors; break;
    default: return 0;
    }
    return FindMatchingBehaviorFromList(list, count, type);
}

CBehavior *CAIObject::FindMatchingBehavior(EBehaviorType type) {
    CBehavior *found = FindMatchingBehviorFromCurrentState(type);
    if (found) return found;
    found = FindMatchingBehaviorFromList(state1Behaviors, state1Count, type);
    if (found) return found;
    found = FindMatchingBehaviorFromList(state2Behaviors, state2Count, type);
    if (found) return found;
    found = FindMatchingBehaviorFromList(state3Behaviors, state3Count, type);
    if (found) return found;
    return FindMatchingBehaviorFromList(state4Behaviors, state4Count, type);
}

CBehavior *CAIObject::FindMatchingBehaviorByCRC(int crc) {
    CBehavior *found = FindMatchingBehaviorFromListByCRC(state1Behaviors, state1Count, crc);
    if (found) return found;
    found = FindMatchingBehaviorFromListByCRC(state2Behaviors, state2Count, crc);
    if (found) return found;
    found = FindMatchingBehaviorFromListByCRC(state3Behaviors, state3Count, crc);
    if (found) return found;
    return FindMatchingBehaviorFromListByCRC(state4Behaviors, state4Count, crc);
}

void CAIObject::EnableBehavior(EBehaviorType type) {
    CBehavior *behavior = FindMatchingBehavior(type);
    if (behavior)
        behavior->Enable();
    else {
        char message[120];
        sprintf(message, "AIObject::EnableBehavior - no\tbehavior matches id\t%d\n", type);
        DebugMsg(message);
    }
}

void CAIObject::DisableBehavior(EBehaviorType type) {
    CBehavior *behavior = FindMatchingBehavior(type);
    if (behavior)
        behavior->Disable();
    else {
        char message[120];
        sprintf(message, "AIObject::DisableBehavior - no behavior matches id %d\n", type);
        DebugMsg(message);
    }
}

int CAIObject::IsBehaviorEnabled(EBehaviorType type) {
    CBehavior *behavior = FindMatchingBehavior(type);
    if (behavior)
        return behavior->enabled;
    char message[120];
    sprintf(message, "AIObject::DisableBehavior - no behavior matches id %d\n", type);
    DebugMsg(message);
    return 0;
}
