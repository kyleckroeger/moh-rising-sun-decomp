// Adapted from Frontline src/ea/sfir.c (CC0) with Codex. See docs/research/frontline-audio.md.
// FIR coefficient design for the sound filters: a windowed-sinc low-pass,
// high-pass or band-pass response for the 8-tap symmetric filter.
struct SNDFIRSTATE {
    float history[8];
    float coeffs[5];
    float low;
    float high;
};

float SNDI_sin(float);
float SNDI_cos(float);

// The setup helper is inferred. The window spans half the order and the
// impulse is centered at that index in the symmetric filter.
static inline void SetupFIR(const int &half, int &mid, int type, SNDFIRSTATE *const &state) {
    mid = half;
    if ((type == 3 || type == 4) && !(state->low <= 0.8f))
        state->low = 0.8f;
}

void calcFIRCoeffs(SNDFIRSTATE* state, int type) {
    int i;
    int mid;
    const int HalfOrder = 4;
    int half = HalfOrder;
    float sum;
    float x;

    const SNDFIRSTATE &band = *state;
    SetupFIR(half, mid, type, state);
    SNDFIRSTATE &filter = *state;
    switch (type) {
    case 2:
        filter.coeffs[mid] = state->high;
        for (i = 1; i <= HalfOrder; i++) {
            x = 3.1415927f * (float)i;
            filter.coeffs[HalfOrder - i] = SNDI_sin(state->high * x) / x;
        }
        break;
    case 3:
        filter.coeffs[mid] = state->low;
        for (i = 1; i <= HalfOrder; i++) {
            x = 3.1415927f * (float)i;
            filter.coeffs[HalfOrder - i] = SNDI_sin(state->low * x) / x;
        }
        break;
    case 4:
        filter.coeffs[mid] = band.high - band.low;
        for (i = 1; i <= HalfOrder; i++) {
            x = 3.1415927f * (float)i;
            filter.coeffs[HalfOrder - i] = 2.0f * SNDI_sin((band.high - band.low) * (x * 0.5f))
                                    * SNDI_cos((band.high + band.low) * (x * 0.5f)) / x;
        }
        break;
    }
    x = 0.7853982f;
    sum = 0.0f;
    for (i = 0; i <= half; i++) {
        if (type == 2 || type == 4) {
            state->coeffs[i] *= 0.54f - 0.46f * SNDI_cos(x * (float)i);
            sum += state->coeffs[i];
        } else if (type == 3) {
            state->coeffs[i] *= SNDI_cos(x * (float)i) * 0.46f - 0.54f;
            if (i % 2 == 0)
                sum += state->coeffs[i];
            else
                sum -= state->coeffs[i];
        }
    }
    // Account for the high-pass impulse, then count the center tap only
    // once in the symmetric sum. This single pass preserves the load order.
    do {
        if (type == 3) {
            state->coeffs[mid] += 1.0f;
            sum += 1.0f;
        }
        float center = state->coeffs[mid];
        sum = 2.0f * sum - center;
    } while (false);
    if (!(sum >= 0.0f))
        sum *= -1.0f;
    // Walk the stored half of the response from its left edge to the center.
    float *center = &state->coeffs[half];
    float *left = center - HalfOrder;
    for (i = 0; i <= HalfOrder; ++i)
        left[i] /= sum;
}
