// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
struct ECHOSTATE {
    int (*filter)(void*, int, void*, void*, int);
    void (*restore)(void*);
    ECHOSTATE* next;
    int unknown0c;
    int unknown10;
    int unknown14;
    unsigned char unknown18[2];
    unsigned char nextMode;
    unsigned char unknown1b;
    float* buffer;
    void* memory;
    int position;
    int length;
    float gain;
    float negGain;
};

int SFILTER_echo(void* p, int count, void* in, void* out, int) {
    int length;
    ECHOSTATE* state = (ECHOSTATE*)p;
    if (state->next) {
        length = state->next->filter(state->next, count, out, in, state->nextMode);
        if (length <= 0)
            return length;
    }
    float* source = (float*)in;
    float* dest = (float*)out;
    int left = count;
    while (left > 0) {
        if (state->position >= state->length)
            state->position = 0;
        length = state->length - state->position;
        if (length > left)
            length = left;
        float* delay = &state->buffer[state->position];
        float* input = source;
        float* output = dest;
        float* end = output + length;
        // Mixer blocks and the circular delay are sized in groups of four.
        while (output < end) {
            float samples[4];
            samples[0] = delay[0] * state->gain + input[0] + 1e-20f;
            samples[1] = delay[1] * state->gain + input[1] + 1e-20f;
            samples[2] = delay[2] * state->gain + input[2] + 1e-20f;
            samples[3] = delay[3] * state->gain + input[3] + 1e-20f;
            output[0] = samples[0] * state->negGain + delay[0];
            output[1] = samples[1] * state->negGain + delay[1];
            output[2] = samples[2] * state->negGain + delay[2];
            output[3] = samples[3] * state->negGain + delay[3];
            delay[0] = samples[0];
            delay[1] = samples[1];
            delay[2] = samples[2];
            delay[3] = samples[3];
            input += 4;
            output += 4;
            delay += 4;
        }
        left -= length;
        source += length;
        dest += length;
        state->position += length;
    }
    return count;
}
