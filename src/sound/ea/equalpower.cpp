// AI-assisted GR8E69 reconstruction. See docs/Sound.md.
#include "SoundGainPair.h"

float SNDI_sin(float);
float SNDI_cos(float);

// Keep the last four-byte constant separate from the aligned integer conversion.
static const float quarterTurn[] __attribute__((section(".rodata.quarterTurn"))) = {1.57079633f};

void SNDI_equalpower(SNDGAINPAIR* pair, int end, int start, int position) {
    float a = (float)end * (1.0f / 65535.0f) * 2.0f * 3.14159265f;
    float b = (float)start * (1.0f / 65535.0f) * 2.0f * 3.14159265f;
    float c = (float)position * (1.0f / 65535.0f) * 2.0f * 3.14159265f;
    float angle = (c - b) / (a - b) * quarterTurn[0];
    pair->sine = SNDI_sin(angle);
    pair->cosine = SNDI_cos(angle);
}
