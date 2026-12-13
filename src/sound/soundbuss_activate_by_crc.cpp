// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundManager.h"

#include "SoundBuss.h"

#ifdef DECOMP_COMPARE
int cSoundBussMan::ActivateBuss(unsigned int crc) {
    cSoundBuss *buss = FindBuss(crc);
    if (buss && inactive.head.prev->data != buss) {
        buss->ActivateBuss();
        AddActiveBusses(buss);
    }
    return 1;
}
#endif
