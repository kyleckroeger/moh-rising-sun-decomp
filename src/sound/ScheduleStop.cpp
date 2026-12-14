// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

extern int g_bDisableSound;

void SoundSchedule::RemoveSound(unsigned int id) {
    if (g_bDisableSound) return;
    dwi::list<SoundEntry *>::iterator it = entries.begin();
    while (it != entries.end()) {
        if ((*it)->eventID == id) {
            (*it)->Stop();
            it = Remove(it);
        } else it++;
    }
}
