// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#ifdef DECOMP_COMPARE
inline SoundEvent::SoundEvent(const SoundEvent &other) {
    *this = other;
    listener = 0;
    emitter = 0;
}

inline Moh3SoundEvent::Moh3SoundEvent(const Moh3SoundEvent &other) : SoundEvent(other) {
    emitter = other.emitter;
    listener = other.listener;
    field_08 = other.field_08;
    field_1c = other.field_1c;
    int *out = field_10;
    const int *in = other.field_10;
    for (int i = 3; i != 0; --i) *out++ = *in++;
    field_0c = other.field_0c;
    field_24 = other.field_24;
    field_28 = other.field_28;
    field_2c = other.field_2c;
    field_30 = other.field_30;
    volume = other.volume;
    field_38 = other.field_38;
}

inline SceneNodeSoundEmitter::SceneNodeSoundEmitter() {}

VehicleMvmtSoundEvent::VehicleMvmtSoundEvent(const VehicleMvmtSoundEvent &other)
    : Moh3SoundEvent(other) {
    *this = other;
}
#endif
