// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#ifdef DECOMP_COMPARE
#include "PathTrack.h"

extern "C" void PATHI_sortprojects(void) {
    for (unsigned int i = 0; i < 4; i++) {
        for (unsigned int j = i + 1; j < 4; j++) {
            if ((int)pfstates[i].id > (int)pfstates[j].id) {
                PATHSTATEVIEW* lhs = pfstates + i;
                PATHSTATEVIEW* rhs = &pfstates[j];
                PATHSTATEVIEW temp = *lhs;
                *lhs = *rhs;
                *rhs = temp;
            }
        }
    }
}
#endif
