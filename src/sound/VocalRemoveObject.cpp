// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "NPCVocal.h"

#include "SoundManager.h"
#include "SoundQueue.h"

#ifdef DECOMP_COMPARE
void NPCVocalMan::RemoveVocal(void *object, int stop) {
    if (!object) return;
    for (Iterator it = playing.begin(); it != playing.end(); it++) {
        if ((*it).object.Get() == object) {
            if (stop == 1) g_SoundMan.GetSchedule().RemoveSound((*it).handle);
            EraseSoundCopy(playing, it);
            break;
        }
    }
}
#endif
