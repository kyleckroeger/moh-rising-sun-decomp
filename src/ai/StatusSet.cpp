// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AITargeting.h"

void CAIStatus::SetVarValue(aistatus_var var, int value) {
    if (var == 11 && value == 15) values[0] = 0;
    values[var] = value;
}
