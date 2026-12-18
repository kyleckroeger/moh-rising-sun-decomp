// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundManager.h"
#include "SoundBuss.h"
#include "SoundQueue.h"

void cSoundBussMan::AddActiveBusses(cSoundBuss *buss) {
    if (++activeCount > 3) {
        dwi::list<cSoundBuss *>::iterator it(0);
        it = active.begin();
        (*it)->DeactivateBuss();
        AddInactiveRetroFit(*it);
        activeCount--;
    }
    RemoveOldestBussIfFull(active);
    active.push_back(buss);
}
