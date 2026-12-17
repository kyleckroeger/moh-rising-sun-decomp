// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventCopy.h"

inline SceneNodeSoundEmitter::SceneNodeSoundEmitter() {}

VehicleMvmtSoundEvent::VehicleMvmtSoundEvent(const VehicleMvmtSoundEvent &other)
    : Moh3SoundEvent(other) {
    *this = other;
}
