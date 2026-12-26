// AI-assisted reconstruction from GR8E69. The status variables' inline methods. Only two files compiled them: AIStatus.cpp,
// whose MatchStatus has GetVarValue inlined, and AIObject.cpp, after its last use of them, for it calls them and the linker
// kept its weak copies. Every other caller had only the declarations. This header and its name are inferred from that.
#ifndef GAME_CAI_STATUS_INLINE_H
#define GAME_CAI_STATUS_INLINE_H
#include "CAIObject.h"

inline int CAIStatus::GetVarValue(aistatus_var var) const {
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

inline void CAIStatus::SetVarValue(aistatus_var var, int value) {
    if (var == 11 && value == 15)
        values[0] = 0;
    values[var] = value;
}

#endif
