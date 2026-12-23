// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundManager.h"

#include "SoundBuss.h"

int cSoundBussMan::ActivateBuss(unsigned int crc) {
    cSoundBuss *buss = FindBuss(crc);
    if (buss) {
        dwi::list<cSoundBuss *>::iterator last = inactive.end();
        last--;
        if (*last != buss) {
            buss->ActivateBuss();
            AddActiveBusses(buss);
        }
    }
    return 1;
}
