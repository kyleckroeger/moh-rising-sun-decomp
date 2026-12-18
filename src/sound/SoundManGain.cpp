// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundManager.h"

static const float minVolume[] __attribute__((section(".rodata.vol"), aligned(4))) = {0.0f};
static const float maxVolume[] __attribute__((section(".rodata.vol"), aligned(4))) = {1.0f};

void cSoundMan::SetSfxVol(float gain) {
    if (!(gain >= minVolume[0]))
        gain = minVolume[0];
    if (!(gain <= maxVolume[0]))
        gain = maxVolume[0];
    soundVolume = gain;
    dwi::list<SoundEntryStream *> storage;
    storage.reserve(10);
    dwi::list<SoundEntryStream *> &streams = storage;
    schedule.GetAllStreams(streams);
    for (dwi::list<SoundEntryStream *>::iterator it = storage.begin(); it != storage.end(); it++)
        (*it)->SetVolume((*it)->volume);
}
