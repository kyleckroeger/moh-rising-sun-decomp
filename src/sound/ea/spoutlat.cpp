// SNDPROFILE_outputlatency: the platform's output latency once the sound system is running.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDGlobals.h"

int SNDPLATFORM_outputlatency(void);

extern "C" int SNDPROFILE_outputlatency(void) {
    int latency;

    if (sndgs.running)
        latency = SNDPLATFORM_outputlatency();
    else
        latency = 0;
    return latency;
}
