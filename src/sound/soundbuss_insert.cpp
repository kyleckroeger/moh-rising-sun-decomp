// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundManager.h"

#include "SoundBuss.h"

#ifdef DECOMP_COMPARE
extern "C" void *memcpy(void *, const void *, unsigned int);

void cSoundBuss::InsertSoundBus(BussEvent *event, int index) {
    if (index < 8) {
        memcpy(&events[index], event, sizeof(BussEvent));
        events[index].time = events[index].timeValue;
        ++eventCount;
    }
}
#endif
