// MIX_filteradd: add a filter stage to a mixer voice's chain (SNDCTRL_filteradd).
// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
#include "SNDMixer.h"

void* SNDMEMI_allocz(int);

extern "C" void MIX_filteradd(int index, int channelIndex, SNDFILTERDEF* spec) {
    SNDMIXVOICE* voice = &sndmix.voices[index];
    SFILTER* filter = (SFILTER*)SNDMEMI_allocz(spec->size);
    spec->init(filter, spec->args, channelIndex);
    filter->priority = spec->priority;
    filter->process = spec->process;
    filter->restore = spec->restore;
    filter->port = 0;
    SFILTER_add(&voice->filters, filter);
}
