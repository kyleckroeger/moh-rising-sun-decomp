// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundManager.h"

#include "SoundBuss.h"

void cSoundBussMan::ApplyInactiveBusses(SoundEntry *entry) {
    dwi::list<cSoundBuss *>::iterator it(0);
    const unsigned int *crcs = entry->bussCRCs;
    for (it = inactive.begin(); it != inactive.end(); it++) {
        cSoundBuss *buss = *it;
        if (!buss) continue;
        const unsigned int *wanted = crcs;
        int i = 0;
        do {
            if (buss->crc == *wanted) {
                entry->SetVolume(entry->volumeLimit * (*it)->volume);
                break;
            }
            wanted++;
        } while (++i < 8);
    }
}
