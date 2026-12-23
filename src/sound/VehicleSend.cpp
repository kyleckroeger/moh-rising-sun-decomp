// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

extern VehicleMvmtSoundMan s_vehSoundMan;

int VehicleMvmtSoundEvent::SendEvent() {
    if (CheckValidInputs() != 1) return 0;
    speed = GetObjSpeed();
    if (!(speed <= 0.0f)) state = 2;
    if (oneShot) {
        if (!mode) PlayOneshotSound();
    } else {
        if (mode < 2) UpdateVehicleSound(2);
    }
    unsigned int next = s_vehSoundMan.nextID++;
    id = next;
    s_vehSoundMan.AddVehicleMvmtSound(*this);
    return id;
}
