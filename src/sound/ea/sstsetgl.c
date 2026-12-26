// SNDSTRM_setgreedylevel: pass a stream's greedy level to its file stream.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDStream.h"

extern "C" void STREAM_setgreedylevel(int, int);

extern "C" int SNDSTRM_setgreedylevel(int stream, int level) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    STREAM_setgreedylevel(record->handle, level);
    return 0;
}
