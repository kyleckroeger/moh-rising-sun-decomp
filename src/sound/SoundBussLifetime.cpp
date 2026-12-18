// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundManager.h"
#include "SoundBuss.h"
#include "SoundQueue.h"

cSoundBussMan::cSoundBussMan() {
    busses = 0;
    bussCount = 0;
}

void cSoundBussMan::Init() {
    inactive.reserve(3);
    active.reserve(3);
    inactive.resize(3);
    active.resize(3);
    busses = 0;
    bussCount = 0;
    activeCount = 0;
    InitSoundBussFreeList();
}

void cSoundBussMan::Shutdown() {
    dwi::ResetList(inactive);
    dwi::ResetList(active);
    busses = 0;
    bussCount = 0;
    ShutdownSoundBussMan();
}
