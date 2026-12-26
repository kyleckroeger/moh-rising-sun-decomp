// Angles in 1/16777216 of a turn. See docs/Geometry.md.
extern "C" float sinf(float), cosf(float);

// The two numbered functions stand in for ones that the linker dropped: the constants of an angle's conversion stand twice
// before MathSinCos's own. That they took the sine and the cosine is a guess.
float RemovedFunction1(int angle) {
    return sinf(angle * (6.2831853071795864769f / 16777216.0f));
}

float RemovedFunction2(int angle) {
    return cosf(angle * (6.2831853071795864769f / 16777216.0f));
}

void MathLLAngleInit() {}

void MathSinCos(int angle, float *sine, float *cosine) {
    float radians = angle * (6.2831853071795864769f / 16777216.0f);
    *sine = sinf(radians);
    *cosine = cosf(radians);
}
