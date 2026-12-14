// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

extern int g_bDisableSound;

int SoundSchedule::GetAllStreams(dwi::list<SoundEntryStream *> &out) {
    dwi::list<SoundEntryStream>::iterator it(0);
    int count = 0;
    if (g_bDisableSound) return 0;
    for (it = streams.begin(); it != streams.end(); it++) {
        out.push_back(&*it);
        ++count;
    }
    return count;
}

int SoundSchedule::GetAllBankSounds(dwi::list<SoundEntryBank *> &out) {
    dwi::list<SoundEntryBank>::iterator it(0);
    int count = 0;
    if (g_bDisableSound) return 0;
    for (it = banks.begin(); it != banks.end(); it++) {
        out.push_back(&*it);
        ++count;
    }
    return count;
}
