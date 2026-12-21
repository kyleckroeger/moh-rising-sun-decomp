// AI-assisted reconstruction of the EA-XA loop unpacker in supxalf.cpp.
// The state record and member names are inferred. See docs/Sound.md.
#include "SndEAXA.h"

struct UNPACKINITPARAMS {
    void* data;
    void* loopData;
    int field8;
    int length;
    int loopstart;
    int loopend;
    int field18[3];
    int field24;
    int (*getframe)(void*);
};
struct UNPACKXALOOPSTATE {
    int (*unpack)(void*, int, void*, void*, int);
    void (*restore)(void*);
    char field8[20];
    Snd::CEAXABLKDecf* decoder;
    int position;
    int loopstart;
    int loopend;
    void* loopData;
    int mode;
    void* data;
    int length;
    int savedState;
    int started;
    int restartstart;
    int restartend;
    Snd::XAFSTATE saved;
};

int SFILTER_unpackxalf(void* data, int count, void*, void* out, int) {
    UNPACKXALOOPSTATE* state = (UNPACKXALOOPSTATE*)data;
    int decoded;
    int total = 0;
    float* destination = (float*)out;

    if (state->mode <= 2) {
        // decodexac uses the two floats before its output for prediction history.
        float discard[2 + 28];
        int frames;
        if (!state->started) {
            frames = state->restartstart / 28 * 28;
            state->decoder->Feed(state->data, frames * 4, frames);
            state->started = 1;
        }
        while (count) {
            decoded = state->decoder->Decode(&destination, count);
            destination += decoded;
            state->position += decoded;
            total += decoded;
            if (decoded < count) {
                count -= decoded;
                frames = state->restartstart % 28;
                state->position = state->restartstart - frames;
                int length = state->restartend - state->position + 1;
                state->decoder->Feed((char*)state->data + state->position / 28 * 15, length * 4, length);
                Snd::XAFSTATE prediction;
                if (!state->savedState) {
                    prediction = state->decoder->GetState();
                    state->saved.previous0 = prediction.previous0;
                    state->saved.previous1 = prediction.previous1;
                    decoded = state->decoder->Decode(&destination, count);
                    destination += decoded;
                    state->position += decoded;
                    total += decoded;
                    count -= decoded;
                    state->savedState = 1;
                } else {
                    prediction.previous0 = state->saved.previous0;
                    prediction.previous1 = state->saved.previous1;
                    state->decoder->SetState(&prediction);
                    float* scratch = discard + 2;
                    state->position += state->decoder->Decode(&scratch, frames);
                }
            } else {
                count -= decoded;
            }
        }
    } else {
        while (count > 0) {
            decoded = state->decoder->Decode(&destination, count);
            destination += decoded;
            state->position += decoded;
            total += decoded;
            count -= decoded;
            if (decoded < count) {
                state->position = state->loopstart;
                int length = state->loopend - state->position + 1;
                state->decoder->Feed(state->loopData, length * 4, length);
            }
        }
    }
    return total;
}

int SFILTER_unpackgetframexalf(void* data) {
    return ((UNPACKXALOOPSTATE*)data)->position;
}

void SFILTER_unpackxalfrestore(void* data) {
    if (((UNPACKXALOOPSTATE*)data)->decoder)
        delete ((UNPACKXALOOPSTATE*)data)->decoder;
}

void SFILTER_unpackxalfinit(void* data, UNPACKINITPARAMS* params) {
    UNPACKXALOOPSTATE* state = (UNPACKXALOOPSTATE*)data;

    state->unpack = SFILTER_unpackxalf;
    state->restore = SFILTER_unpackxalfrestore;
    state->loopData = params->loopData;
    int zero = 0;
    state->position = zero;
    state->mode = params->field24;
    state->loopstart = params->loopstart;
    state->loopend = params->loopend;
    state->decoder = new Snd::CEAXABLKDecf;
    params->getframe = SFILTER_unpackgetframexalf;
    if (state->mode <= 2) {
        state->data = params->data;
        state->length = params->length;
        state->savedState = zero;
        state->started = zero;
        state->restartstart = params->loopstart;
        state->restartend = params->loopend;
    } else {
        state->decoder->Feed(params->data, state->loopstart * 4, state->loopstart);
    }
}
