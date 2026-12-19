// Adapted from the Frontline reconstruction of sflpf.c (CC0).
// See docs/research/frontline-batch.md for attribution and GR8E69 evidence.
// The one-pole (RC) low-pass filter. Field meanings beyond the code are not
// established.
struct LPFRCSTATE {
    int (*process)(void*, int, void*, void*, int);
    int field04;
    LPFRCSTATE* input;
    int field0c;
    int field10;
    int field14;
    unsigned char unknown18[2];
    unsigned char field1a;
    unsigned char field1b;
    float output;
    float feedback;
    float gain;
};

void SFILTER_modifyLPFRC(LPFRCSTATE* state, int* parameters) {
    state->gain = 2.0f * parameters[0] / parameters[1];
    state->feedback = 1.0f - state->gain;
    state->gain = state->gain * (1.0f / 256.0f) * parameters[2];
    state->feedback = state->feedback * (1.0f / 256.0f) * parameters[2];
}
