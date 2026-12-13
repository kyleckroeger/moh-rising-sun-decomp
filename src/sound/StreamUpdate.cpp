// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

void SoundEntryStream::UpdatePlayStatus() {
    int status[4];
    unsigned int request[4];
    SNDSTRM_status(stream, status);
    SNDSTRM_requeststatus(status[1], request);
    requestState = request[0];
    remainingMs = request[2];
    if (looping && status[0] == 1) {
        int size;
        BIG_locateentryz(g_SoundMan.levelStreamHeader, 0, patch, &fileOffset, &size);
        SNDSYS_leavecritical();
        nextHandle = SNDSTRM_queuefile(stream, 0, g_SoundMan.GetStreamName(), fileOffset);
        SNDSYS_entercritical();
    }
    if (handle != nextHandle) handle = nextHandle;
}
