// AI-assisted view of the bounded audio buss lists.
// See docs/research/audio-scheduling.md. The inline helper name is descriptive.
#ifndef GAME_SOUND_QUEUE_H
#define GAME_SOUND_QUEUE_H
#include "DwiList.h"

class cSoundBuss;
static inline void RemoveOldestBussIfFull(dwi::list<cSoundBuss *> &list) {
    if (list.count == 3)
        list.pop_front();
}
#endif
