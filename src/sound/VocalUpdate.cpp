// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "NPCVocal.h"

#include "SoundEventLists.h"

void NPCVocalMan::Update(float elapsed) {
    if (paused) return;
    RecentIterator record = recent.begin();
    while (record != recent.end()) {
        (*record).remaining -= elapsed;
        if (!((*record).remaining > 0.0f)) record = recent.erase(record);
        else record++;
    }

    Iterator it = playing.begin();
    while (it != playing.end()) {
        if ((*it).counting) {
            (*it).DecrementObjGate(elapsed);
            if ((*it).gate <= 0.0f || !(*it).object.Get())
                it = playing.erase(it);
            else
                it++;
        } else {
            it++;
        }
    }
}
