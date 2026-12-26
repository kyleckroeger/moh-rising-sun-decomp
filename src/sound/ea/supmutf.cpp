// MicroTalk unpacker (supmutf.c): decodes a block in memory through Snd::CMTBLKDecf,
// padding with silence after its end. UNPACKINITPARAMS, CMTBLKDecf and MTFSTATE are
// named by the mangled symbols; the state record (UNPACKMTSTATE, not an original
// name) has members inferred from offsets.
#include "SNDUnpack.h"

extern "C" void* memset(void*, int, unsigned long);

int SFILTER_unpackgetframemtf(void* data) {
    return ((UNPACKMTSTATE*)data)->position;
}

int SFILTER_unpackmtf(void* data, int count, void*, void* out, int) {
    UNPACKMTSTATE* state = (UNPACKMTSTATE*)data;
    float* destination = (float*)out;
    int decoded;

    if (state->position >= state->length)
        return -1;
    decoded = state->decoder->Decode(&destination, count);
    state->position += decoded;
    destination += decoded;
    if (decoded < count) {
        count -= decoded;
        memset(destination, 0, count * 4);
    }
    return 1;
}

void SFILTER_unpackmtfrestore(void* data) {
    if (((UNPACKMTSTATE*)data)->decoder)
        delete ((UNPACKMTSTATE*)data)->decoder;
}

void SFILTER_unpackmtfinit(void* data, UNPACKINITPARAMS* params) {
    UNPACKMTSTATE* state = (UNPACKMTSTATE*)data;

    state->process = SFILTER_unpackmtf;
    state->length = params->length;
    state->position = 0;
    state->codecVersion = params->codecVersion;
    params->getframe = SFILTER_unpackgetframemtf;
    state->restore = SFILTER_unpackmtfrestore;
    state->decoder = new Snd::CMTBLKDecf;
    Snd::MTFSTATE decoderstate;

    decoderstate = state->decoder->GetState();
    decoderstate.version = 1;
    state->decoder->SetState(&decoderstate, 0);
    if (state->codecVersion <= 2)
        state->decoder->SetCodecVersion(0);
    else
        state->decoder->SetCodecVersion(1);
    state->decoder->Feed(params->data, state->length * 4, state->length);
}
