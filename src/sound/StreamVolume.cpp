// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

void SoundEntryStream::SetNormSndVol(float gain) {
    int level = (int)((gain * g_SoundMan.soundVolume) * 127.0f + 0.5f);
    int clipped;
    if (!(level > 127)) {
        if (level >= 0) clipped = level;
        else clipped = 0;
    } else clipped = 127;
    SNDSTRM_vol(stream, clipped);
}
