// RCMP::AUDIO_PLAYER: the movie player's audio, a tap-mode stream fed from a buffer
// allocated through the RCMP system hook.
#include "Rcmp.h"
#include "EACore.h"
#include "SNDGlobals.h"
#include "SNDStream.h"

namespace RCMP {

AUDIO_PLAYER::AUDIO_PLAYER(int channels, int requestId) {
    if (!SNDSYS_inited()) {
        DEBUG_break();
        return;
    }
    buffer = 0;
    request = -1;
    stream = -1;
    SNDPLAYOPTS opts;
    SNDplaysetdef(&opts);
    int size = SNDSTRM_overheadtap(1, 30);
    buffer = rcmp_sys.allocate("AV::audiobuff", size, 0, 0, (int)rcmp_sys.field8);
    stream = SNDSTRM_createtap(channels, &opts, 1, 30, buffer, size);
    request = SNDSTRM_queuerequestid(stream, -1, requestId);
    speed = 1.0f;
}

AUDIO_PLAYER::~AUDIO_PLAYER() {
    if (buffer) {
        SNDSTRM_destroy(stream);
        rcmp_sys.release(buffer);
        buffer = 0;
    }
}

int AUDIO_PLAYER::SetSpeed(unsigned int value) {
    if (stream != -1) {
        SNDSYS_entercritical();
        int result = SNDSTRM_pitchmult(stream, value);
        SNDSYS_leavecritical();
        return result;
    }
    return 0;
}

int AUDIO_PLAYER::StartSound() {
    if (request != -1) {
        SNDSYS_entercritical();
        int result = SNDSTRM_modifyhold(request, 0);
        SNDSYS_leavecritical();
        return result;
    }
    return 0;
}

int AUDIO_PLAYER::SetVol(unsigned int value) {
    if (stream != -1) {
        SNDSYS_entercritical();
        int result = SNDSTRM_vol(stream, value);
        SNDSYS_leavecritical();
        return result;
    }
    return 0;
}

}
