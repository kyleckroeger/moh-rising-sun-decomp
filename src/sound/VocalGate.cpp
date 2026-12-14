// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "NPCVocal.h"

void NPCVocalMan::StartGateCountdown(unsigned int handle) {
    for (Iterator it = playing.begin(); it != playing.end(); it++) {
        if ((*it).handle == handle) (*it).counting = 1;
    }
}
