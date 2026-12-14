// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#ifdef DECOMP_COMPARE
extern VehicleMvmtSoundMan s_vehSoundMan;

int VehicleMvmtSoundEvent::SendEvent() {
    if (CheckValidInputs() != 1) return 0;
    speed = GetObjSpeed();
    if (speed > 0.0f) state = 2;
    if (!oneShot) {
        if (mode < 2) UpdateVehicleSound(2);
    } else if (!mode) PlayOneshotSound();
    id = s_vehSoundMan.nextID++;
    s_vehSoundMan.AddVehicleMvmtSound(*this);
    return id;
}
#endif
