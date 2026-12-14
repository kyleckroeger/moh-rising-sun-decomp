// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundEventInit.h"

struct AEMS_VEHICLEMOVEMENTEVENT {
    int unknown, state, vehicle, mode, oneShot, changes;
};

inline SceneNodeSoundEmitter::SceneNodeSoundEmitter() {}

VehicleMvmtSoundEvent::VehicleMvmtSoundEvent(const AEMS_VEHICLEMOVEMENTEVENT *event) {
    state = event->state;
    vehicle = event->vehicle;
    mode = event->mode;
    oneShot = event->oneShot != 0;
    field_4c = event->changes;
    basePitch = 4096;
    speed = 0.0f;
    id = 0;
    handle = 0;
    field_60 = 0.0f;
    field_64 = 0;
}
