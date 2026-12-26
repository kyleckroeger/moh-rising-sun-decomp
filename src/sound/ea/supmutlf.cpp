// Looping MicroTalk unpacker (supmutlf.c): decodes a block in memory through
// Snd::CMTBLKDecf, resetting the decoder and feeding it from the loop start at the
// end of the block. UNPACKINITPARAMS, CMTBLKDecf and MTFSTATE are named by the mangled
// symbols; the state record (UNPACKMTLSTATE, not an original name) has members
// inferred from offsets.
#include "SNDUnpack.h"

int SFILTER_unpackgetframemtlf(void* data) {
    return ((UNPACKMTLSTATE*)data)->position;
}

int SFILTER_unpackmtlf(void* data, int count, void*, void* out, int) {
    UNPACKMTLSTATE* state = (UNPACKMTLSTATE*)data;
    float* destination = (float*)out;

    while (count > 0) {
        int decoded = state->decoder->Decode(&destination, count);
        destination += decoded;
        count -= decoded;
        state->position += decoded;
        if (decoded < count) {
            Snd::MTFSTATE decoderstate;
            int length;

            state->position = state->loopstart;
            decoderstate.available = 0;
            decoderstate.bits = 0;
            decoderstate.version = 1;
            state->decoder->SetState(&decoderstate, 0);
            length = state->loopend - state->loopstart + 1;
            state->decoder->Feed(state->loopdata, length * 4, length);
        }
    }
    return 1;
}

void SFILTER_unpackmtlfrestore(void* data) {
    if (((UNPACKMTLSTATE*)data)->decoder)
        delete ((UNPACKMTLSTATE*)data)->decoder;
}

void SFILTER_unpackmtlfinit(void* data, UNPACKINITPARAMS* params) {
    UNPACKMTLSTATE* state = (UNPACKMTLSTATE*)data;

    state->process = SFILTER_unpackmtlf;
    state->restore = SFILTER_unpackmtlfrestore;
    state->loopdata = (void*)params->loopdata;
    state->position = 0;
    state->loopstart = params->loopstart;
    state->loopend = params->loopend;
    state->decoder = new Snd::CMTBLKDecf;
    Snd::MTFSTATE decoderstate;

    decoderstate = state->decoder->GetState();
    decoderstate.version = 1;
    state->decoder->SetState(&decoderstate, 0);
    state->decoder->Feed(params->data, state->loopstart * 4, state->loopstart);
    params->getframe = SFILTER_unpackgetframemtlf;
}
