// The low-pass FIR filter. Field meanings are not established beyond what
// the code shows: a filter starts with its process function and an optional
// input filter that is run first.
#include "SNDFilter.h"

void SNDI_fir8(SNDFIRSTATE*, int, void*, void*);
void SNDI_fir8init(SNDFIRSTATE*);
void calcFIRCoeffs(SNDFIRSTATE*, int);

// Unlike the high- and band-pass filters, this one filters the requested
// count after the input filter succeeds, not the count the input returned.
int SFILTER_lpfFIR8(void* filter, int count, void* source, void* destination, int) {
    LPFSTATE* state = static_cast<LPFSTATE*>(filter);
    if (state->in[0]) {
        int result = state->in[0]->process(state->in[0], count, destination, source, state->port);
        if (result <= 0)
            return result;
    }
    SNDI_fir8(reinterpret_cast<SNDFIRSTATE*>(state->fir.history), count, source, destination);
    return count;
}

int SFILTER_createLPFFIR8(LPFSTATE* state) {
    state->in[0] = 0;
    state->in[1] = 0;
    state->out[0] = 0;
    state->out[1] = 0;
    state->unknown1b = 0;
    state->restore = 0;
    state->process = SFILTER_lpfFIR8;
    SNDI_fir8init(reinterpret_cast<SNDFIRSTATE*>(state->fir.history));
    return 0;
}

void SFILTER_modifyLPFFIR8(LPFSTATE* state, int* parameters) {
    state->fir.high = 2.0f * (float)(parameters[0] >> 8) / (float)(parameters[1] >> 8);
    calcFIRCoeffs(reinterpret_cast<SNDFIRSTATE*>(state->fir.history), 2);
}
