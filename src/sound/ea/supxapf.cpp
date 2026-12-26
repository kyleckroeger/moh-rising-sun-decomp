// EA-XA packet unpacker (supxapf.c): decodes packets from the voice's packet
// player through Snd::CEAXABLKDecf, seeding the decoder's prediction state from
// the head of a packet in modes up to 2. UNPACKINITPARAMS, CEAXABLKDecf and
// XAFSTATE are named by the mangled symbols; the state record and the members
// are inferred from offsets.
#include "SNDUnpack.h"

int SNDDRV_getmastervoice(int);
void SNDPKTPLAYI_freeframes(int, int, int);
void* SNDPKTPLAYI_get(int, int, int*, int*);
extern "C" void* memset(void*, int, unsigned long);
int SNDPKTPLAYI_voicetopackethandle(int);
int SNDDRV_getsamplechan(int);

int SFILTER_unpackxapf(void* data, int count, void*, void* out, int) {
    UNPACKXAPACKETSTATE* state = (UNPACKXAPACKETSTATE*)data;
    int frames;
    int total = 0;
    float* destination = (float*)out;
    int predicted = 0;

    if (state->consumed) {
        SNDPKTPLAYI_freeframes(state->handle, state->channel, state->consumed);
        state->consumed = 0;
    }
    while (count > 0) {
        int decoded = state->decoder->Decode(&destination, count);
        state->position += decoded;
        total += decoded;
        destination += decoded;
        state->consumed += decoded;
        if (decoded < count) {
            count -= decoded;
            state->data = SNDPKTPLAYI_get(state->handle, state->channel, &state->length, &frames);
            if (state->data) {
                if (state->codecVersion <= 2)
                    predicted = 1;
                if (predicted) {
                Snd::XAFSTATE prediction;
                prediction.previous0 = ((short*)state->data)[0];
                prediction.previous1 = ((short*)state->data)[1];
                state->decoder->SetState(&prediction);
                state->data = (char*)state->data + 4;
                }
                state->position = 0;
                state->decoder->Feed(state->data, state->length * 4, state->length);
            } else {
                if (count > 0 && state->consumed) {
                    memset(destination, 0, count * 4);
                }
                count = 0;
            }
        } else {
            count -= decoded;
        }
    }
    return total;
}

void SFILTER_unpackxapfrestore(void* data) {
    if (((UNPACKXAPACKETSTATE*)data)->decoder)
        delete ((UNPACKXAPACKETSTATE*)data)->decoder;
}

void SFILTER_unpackxapfinit(void* data, UNPACKINITPARAMS* params) {
    UNPACKXAPACKETSTATE* state = (UNPACKXAPACKETSTATE*)data;

    state->process = SFILTER_unpackxapf;
    state->restore = SFILTER_unpackxapfrestore;
    state->handle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(params->voice));
    state->channel = SNDDRV_getsamplechan(params->voice);
    int zero = 0;
    state->codecVersion = params->codecVersion;
    state->data = (void*)zero;
    state->length = params->length;
    state->position = zero;
    state->consumed = zero;
    state->decoder = new Snd::CEAXABLKDecf;
}
