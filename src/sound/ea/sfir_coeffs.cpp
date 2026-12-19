// Adapted from Frontline src/ea/sfir.c (CC0) with Codex. See docs/research/frontline-audio.md.
// FIR coefficient design for the sound filters: a windowed-sinc low-pass,
// high-pass or band-pass response for the 8-tap symmetric filter.
#if defined(DECOMP_COMPARE)
struct SNDFIRSTATE {
    float history[8];
    float coeffs[5];
    float low;
    float high;
};

float SNDI_sin(float);
float SNDI_cos(float);

void calcFIRCoeffs(SNDFIRSTATE* state, int type) {
    int i;
    int mid = 4;
    float sum;
    float x;

    if ((type == 3 || type == 4) && !(state->low <= 0.8f))
        state->low = 0.8f;
    switch (type) {
    case 2:
        state->coeffs[mid] = state->high;
        for (i = 1; i <= mid; i++) {
            x = 3.1415927f * (float)i;
            state->coeffs[4 - i] = SNDI_sin(state->high * x) / x;
        }
        break;
    case 3:
        state->coeffs[mid] = state->low;
        for (i = 1; i <= mid; i++) {
            x = 3.1415927f * (float)i;
            state->coeffs[4 - i] = SNDI_sin(state->low * x) / x;
        }
        break;
    case 4:
        state->coeffs[mid] = state->high - state->low;
        for (i = 1; i <= mid; i++) {
            x = 3.1415927f * (float)i;
            state->coeffs[4 - i] = 2.0f * SNDI_sin((state->high - state->low) * (x * 0.5f))
                                   * SNDI_cos((state->high + state->low) * (x * 0.5f)) / x;
        }
        break;
    }
    float angle = 0.7853982f;
    sum = 0.0f;
    for (i = 0; i <= mid; i++) {
        if (type == 2 || type == 4) {
            state->coeffs[i] *= 0.54f - 0.46f * SNDI_cos(angle * (float)i);
            sum += state->coeffs[i];
        } else if (type == 3) {
            state->coeffs[i] *= SNDI_cos(angle * (float)i) * 0.46f - 0.54f;
            if (i % 2 == 0)
                sum += state->coeffs[i];
            else
                sum -= state->coeffs[i];
        }
    }
    if (type == 3) {
        state->coeffs[mid] += 1.0f;
        sum += 1.0f;
    }
    sum = 2.0f * sum - state->coeffs[mid];
    if (!(sum >= 0.0f))
        sum *= -1.0f;
    for (i = 0; i <= mid; i++)
        state->coeffs[i] /= sum;
}
#endif
