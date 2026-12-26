// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. The variable and comparison meanings are inferred from their uses.
#include "profile.h"
#include <map>
#include "AITargeting.h"
#include "CAIStatusInline.h"

CAIStatus::CAIStatus() {}

CAIStatus::~CAIStatus() {}

int CAIStatus::MatchStatus(aistatus_var var, int target, aistatus_comparison comparison) {
    int value = GetVarValue(var);
    switch (comparison) {
    case 0:
        return value == target;
    case 1:
        if (value != target)
            return 1;
        return 0;
    case 2:
        return value < target;
    case 3:
        return value > target;
    }
    return 0;
}

int CAIStatus::MatchStatus(aistatus_match *match) {
    return MatchStatus(match->var, match->value, match->comparison);
}

int CAIStatus::MatchStatusList(aistatus_match *match, int count) {
    for (; count > 0; count--, match++) {
        if (!MatchStatus(match))
            return 0;
    }
    return 1;
}
