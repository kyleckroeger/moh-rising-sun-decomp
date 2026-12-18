// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLProfiler.h"

using namespace EAGL;

static inline void Record(ProfilerRegion::History* history, unsigned int index,
                          unsigned int elapsed, float value) {
    history[0].total -= history[0].samples[index];
    history[0].samples[index] = (float)elapsed;
    history[0].total += history[0].samples[index];
    history[1].total -= history[1].samples[index];
    history[1].samples[index] = value;
    history[1].total += history[1].samples[index];
}

void ProfilerRegion::ProcessRegion(unsigned int frame) {
    float time = (float)elapsed;
    float value = 0.0f;
    if (!elapsed) {
        if (inactive < 32)
            ++inactive;
    } else {
        if (elapsed > peakCycles)
            peakCycles = elapsed;
        time /= frame;
        value = time * 40.0f;
        inactive = 0;
        if (value > peakScaled)
            peakScaled = value;
    }
    Record(history, gBufferHead, elapsed, value);
}
