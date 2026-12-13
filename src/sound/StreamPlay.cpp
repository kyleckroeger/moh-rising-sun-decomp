// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

int SoundEntryStream::Play() {
    int available = g_SoundMan.GetFreeStream();
    if (available < 0) return -1;

    int offset, size;
    BIG_locateentryz(g_SoundMan.levelStreamHeader, 0, patch, &offset, &size);
    nextHandle = available;
    stream = available;
    SNDSYS_leavecritical();
    handle = SNDSTRM_queuefile(stream, 0, g_SoundMan.GetStreamName(), offset);
    SNDSYS_entercritical();
    fileOffset = offset;
    SetNormSndVol(volume);
    SetSndPitch(pitch);
    if (looping) ++patch;
    return 0;
}
