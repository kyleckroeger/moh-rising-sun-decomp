// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundManager.h"

#include "SoundBuss.h"

#ifdef DECOMP_COMPARE
void cSoundBussMan::ApplyInactiveBusses(SoundEntry *entry) {
    dwi::list<cSoundBuss *>::iterator it(0);
    for (it = inactive.begin(); it != inactive.end(); it++) {
        if (!*it) continue;
        for (int i = 0; i < 8; i++) {
            if ((*it)->crc == entry->bussCRCs[i]) {
                entry->SetVolume(entry->volumeLimit * (*it)->volume);
                break;
            }
        }
    }
}
#endif
