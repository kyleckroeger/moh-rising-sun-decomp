// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundEvents.h"

SoundEvent &SoundEvent::operator=(const SoundEvent &other) {
    emitter = other.emitter;
    listener = other.listener;
    field_08 = other.field_08;
    field_1c = other.field_1c;
    int *out = field_10;
    const int *in = other.field_10;
    for (int i = 3; i != 0; --i) *out++ = *in++;
    field_0c = other.field_0c;
    return *this;
}
