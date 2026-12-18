// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundManager.h"
#include "SoundBuss.h"
#include "SoundQueue.h"

void cSoundBussMan::AddInactiveRetroFit(cSoundBuss *buss) {
    RemoveOldestBussIfFull(inactive);
    inactive.push_back(buss);
}
