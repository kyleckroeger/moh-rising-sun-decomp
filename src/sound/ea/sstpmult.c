// SNDSTRM_pitchmult: store a stream's pitch multiplier and apply it to its voice.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDStream.h"

extern "C" int SNDpitchmult(int, int);

extern "C" int SNDSTRM_pitchmult(int stream, int multiplier) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    if (multiplier > 16384)
        multiplier = 16384;
    record->opts.pitchMult = multiplier;
    SNDpitchmult(record->voice, multiplier);
    return 0;
}
