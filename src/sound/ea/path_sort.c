// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#include "PathTrack.h"

void PATHI_sortprojects(void) {
    int i;
    int j;
    PATHSTATEVIEW temp;

    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 4; j++) {
            if ((int)pfstates[i].id > (int)pfstates[j].id) {
                temp = pfstates[i];
                pfstates[i] = pfstates[j];
                pfstates[j] = temp;
            }
        }
    }
}
