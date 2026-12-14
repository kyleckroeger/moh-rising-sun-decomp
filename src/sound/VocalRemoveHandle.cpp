// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "NPCVocal.h"

#include "SoundManager.h"
#include "SoundQueue.h"

#ifdef DECOMP_COMPARE
void NPCVocalMan::RemoveVocal(unsigned int handle, int stop) {
    for (Iterator it = playing.begin(); it != playing.end(); it++) {
        if ((*it).handle == handle) {
            if (stop == 1) g_SoundMan.GetSchedule().RemoveSound((*it).handle);
            EraseSoundCopy(playing, it);
            break;
        }
    }
}
#endif
