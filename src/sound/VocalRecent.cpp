// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "NPCVocal.h"

int NPCVocalMan::HasVocalPlayedRecently(int patch, int mask) {
    RecentIterator it(0);
    ResolveBankMask(mask);
    for (it = recent.begin(); it != recent.end(); it++) {
        if ((*it).patch == patch && (*it).bankMask == mask) return 1;
    }
    return 0;
}
