// The resampling filter's initialisation (sfrsf.c): the state's
// process function is SFILTER_rsf, its input and position words and two
// halfwords are cleared, the resampling routine is rsflc unless the second
// argument is set, and the four history samples are cleared. RSFSTATE and
// rsflc are named by the symbols; the other field meanings are not established.
#include "SoundResampler.h"

extern "C" void rsflc(int count, float* in, float* out, int* index, unsigned int* fraction, int stephigh, unsigned int steplow);

void SFILTER_rsfinit(RSFSTATE* state, int, int custom) {
    state->process = SFILTER_rsf;
    state->restore = 0;
    state->position = 0;
    state->started = 0;
    state->lead = 0;
    if (custom == 0)
        state->interpolate = rsflc;
    for (int i = 0; i < 4; i++)
        state->history[i] = 0.0f;
}
