// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "NPCVocal.h"

#include "SoundQueue.h"

#ifdef DECOMP_COMPARE
void NPCVocalMan::Update(float elapsed) {
    if (paused) return;
    RecentIterator record = recent.begin();
    while (record != recent.end()) {
        (*record).remaining -= elapsed;
        if ((*record).remaining > 0.0f) record++;
        else record = recent.erase(record);
    }

    Iterator it = playing.begin();
    while (it != playing.end()) {
        if ((*it).counting) {
            (*it).DecrementObjGate(elapsed);
            if (!((*it).gate > 0.0f) || !(*it).object) {
                it = EraseSoundCopy(playing, it);
                continue;
            }
        }
        it++;
    }
}
#endif
