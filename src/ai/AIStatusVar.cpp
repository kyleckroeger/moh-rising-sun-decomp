// Codex-assisted adaptation from Frontline src/game/AIStatus.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "AITargeting.h"

// MatchStatus inlines the same dispatch with the Rising Sun variable numbers.
int CAIStatus::GetVarValue(aistatus_var var) const {
    int value = 0;
    switch (var) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
    case 11:
        value = values[var];
        break;
    case 5:
        value = s_paioAttacker->ComputeStatusDistance(s_pTarget);
        break;
    case 7:
        value = s_paioAttacker->ComputeStatusThreatValue(s_pTarget);
        break;
    case 8:
        value = s_paioAttacker->ComputeStatusLOSValue(s_pTarget);
        break;
    case 9:
        value = s_paioAttacker->ComputeStatusExponentialDistance(s_pTarget);
        break;
    case 10:
        value = s_paioAttacker->ComputeStatusIsEnemy(s_pTarget);
        break;
    }
    return value;
}
