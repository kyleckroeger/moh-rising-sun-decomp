// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

int SoundEntryStream::Stop() {
    SNDSYS_entercritical();
    int result = SNDstop(handle);
    SNDSTRM_purge(stream);
    field_4c = 1;
    stopAfterFade = 0;
    SetVolume(0.0f);
    fadeTarget = -1.0f;
    SNDSYS_leavecritical();
    return result < 0 ? -1 : 0;
}
