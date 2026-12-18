// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "Moh3SoundEvents.h"

extern "C" void SNDSYS_entercritical();
extern "C" void SNDSYS_leavecritical();

static const float muted[] __attribute__((section(".rodata.muted"), aligned(4))) = {0.0f};

void AmbientStreamSoundEvent::Pause(bool pause) {
    dwi::list<SoundEntryStream *> storage;
    storage.reserve(10);
    dwi::list<SoundEntryStream *> &streams = storage;

    g_SoundMan.GetSchedule().GetAllStreams(streams);
    SNDSYS_entercritical();
    for (dwi::list<SoundEntryStream *>::iterator it = storage.begin(); it != storage.end(); it++) {
        SoundEntryStream *stream = *it;
        if (pause == true) {
            stream->SetNormSndVol(muted[0]);
            stream->SetSndPitch(0);
        } else {
            stream->SetUnPauseVolumes(volume);
        }
    }
    SNDSYS_leavecritical();
}
