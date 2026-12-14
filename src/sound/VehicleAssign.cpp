// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

VehicleMvmtSoundEvent &VehicleMvmtSoundEvent::operator=(const VehicleMvmtSoundEvent &other) {
    state = other.state;
    vehicle = other.vehicle;
    mode = other.mode;
    oneShot = other.oneShot;
    field_4c = other.field_4c;
    basePitch = other.basePitch;
    speed = other.speed;
    id = other.id;
    handle = other.handle;
    field_60 = other.field_60;
    field_64 = other.field_64;
    source.SetSceneNode(other.source.node.Get());
    return *this;
}

void VehicleMvmtSoundEvent::SetEmitter(SoundEmitter *value) {
    emitter = &source;
    source.SetSceneNode(((SceneNodeSoundEmitter *)value)->node.Get());
}
