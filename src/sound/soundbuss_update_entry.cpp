// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundManager.h"

#include "SoundBuss.h"

int cSoundBuss::UpdateBussEntry(SoundEntry *entry) {
    bool associated = false;
    if (!active) return 0;
    for (int i = 0; i < 8; ++i) {
        if (crc == entry->bussCRCs[i]) {
            associated = true;
            break;
        }
    }
    if (!associated) return 0;
    if (!(clock >= events[currentEvent].timeValue)) {
        if (!entry->bussStepReady) {
            float fade = events[currentEvent].target;
            float volume = entry->volume;
            entry->bussStep = (entry->volumeLimit * fade - volume) / events[currentEvent].timeValue;
            entry->bussStepReady = 1;
        }
        entry->SetVolume(entry->volume + entry->bussStep);
    }
    if (!(clock <= events[currentEvent].time)) entry->bussStepReady = 0;
    return 1;
}
