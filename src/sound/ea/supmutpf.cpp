// MicroTalk packet unpacker (supmutpf.c): decodes packets from the voice's
// packet player through Snd::CMTBLKDecf. A packet with no flag word restarts the
// decoder state; modes above 2 use codec version 1. UNPACKINITPARAMS, CMTBLKDecf
// and MTFSTATE are named by the mangled symbols; the state record and the members
// are inferred from offsets.
#include "SNDUnpack.h"

int SNDDRV_getmastervoice(int);
void SNDPKTPLAYI_freeframes(int, int, int);
unsigned char* SNDPKTPLAYI_get(int, int, int*, int*);
extern "C" void* memset(void*, int, unsigned long);
int SNDPKTPLAYI_voicetopackethandle(int);
int SNDDRV_getsamplechan(int);

int SFILTER_unpackmtpf(void* data, int count, void*, void* out, int) {
    UNPACKMTPACKETSTATE* state = (UNPACKMTPACKETSTATE*)data;
    int frames;
    int total = 0;
    float* destination = (float*)out;
    Snd::MTFSTATE decoderstate;

    if (state->consumed) {
        SNDPKTPLAYI_freeframes(state->handle, state->channel, state->consumed);
        state->consumed = 0;
    }
    while (count > 0) {
        int decoded = state->decoder->Decode(&destination, count);
        state->position += decoded;
        destination += decoded;
        state->consumed += decoded;
        total += decoded;
        if (decoded < count) {
            count -= decoded;
            state->data = SNDPKTPLAYI_get(state->handle, state->channel, &state->length, &frames);
            if (state->data) {
                state->position = 0;
                if (state->codecVersion <= 2) {
                    if (frames == 0) {
                        decoderstate = state->decoder->GetState();
                        decoderstate.version = 1;
                        state->decoder->SetState(&decoderstate, 0);
                    } else {
                        decoderstate = state->decoder->GetState();
                        decoderstate.version = 0;
                        state->decoder->SetState(&decoderstate, 0);
                    }
                    state->decoder->SetCodecVersion(0);
                } else {
                    int flags = frames;
                    if (flags == 0) {
                        decoderstate = state->decoder->GetState();
                        decoderstate.available = flags;
                        decoderstate.version = 1;
                    } else {
                        decoderstate = state->decoder->GetState();
                        decoderstate.version = 0;
                    }
                    state->decoder->SetState(&decoderstate, 0);
                    state->decoder->SetCodecVersion(1);
                }
                state->decoder->Feed(state->data + 1, state->length * 4, state->length);
            } else {
                if (count > 0 && state->consumed)
                    memset(destination, 0, count * 4);
                state->length = 0;
                count = 0;
            }
        } else {
            count -= decoded;
        }
    }
    return total;
}

void SFILTER_unpackmtpfrestore(void* data) {
    if (((UNPACKMTPACKETSTATE*)data)->decoder)
        delete ((UNPACKMTPACKETSTATE*)data)->decoder;
}

void SFILTER_unpackmtpfinit(void* data, UNPACKINITPARAMS* params) {
    UNPACKMTPACKETSTATE* state = (UNPACKMTPACKETSTATE*)data;

    state->process = SFILTER_unpackmtpf;
    int zero = 0;
    state->handle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(params->voice));
    state->channel = SNDDRV_getsamplechan(params->voice);
    state->data = (unsigned char*)zero;
    state->position = zero;
    state->codecVersion = params->codecVersion;
    state->length = params->length;
    state->restore = SFILTER_unpackmtpfrestore;
    state->decoder = new Snd::CMTBLKDecf;
    state->consumed = zero;
}
