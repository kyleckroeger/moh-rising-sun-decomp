// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundManager.h"

#include "SoundBuss.h"

extern "C" void *memcpy(void *, const void *, unsigned int);

void cSoundBuss::InsertSoundBus(BussEvent *event, int index) {
    if (index < 8) {
        int size = sizeof(BussEvent);
        BussEvent *slot = &events[index];
        memcpy(slot, event, size);
        events[index].time = events[index].timeValue;
        ++eventCount;
    }
}
