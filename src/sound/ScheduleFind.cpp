// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

extern int g_bDisableSound;

void SoundSchedule::GetSoundEntries(unsigned int id, dwi::list<SoundEntry *> &out) {
    out.clear();
    if (g_bDisableSound) return;
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        if ((*it)->eventID == id) out.push_back(*it);
    }
}
