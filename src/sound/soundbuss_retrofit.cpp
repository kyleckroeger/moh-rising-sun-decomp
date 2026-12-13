// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundManager.h"

#include "SoundBuss.h"

#ifdef DECOMP_COMPARE
int cSoundBuss::RetroFit(SoundEntry *entry) {
    bool associated = false;
    for (int i = 0; i < 8; ++i) {
        if (crc == entry->bussCRCs[i]) {
            associated = true;
            break;
        }
    }
    if (!associated || !active) return 0;
    for (int j = 0; j < currentEvent; ++j)
        entry->SetVolume(entry->volumeLimit * events[j].target);
    entry->bussStep = (entry->volumeLimit * events[currentEvent].target - entry->volume)
                      / events[currentEvent].timeValue;
    entry->bussStepReady = 1;
    entry->SetVolume(clock * entry->bussStep + entry->volume);
    return 1;
}
#endif
