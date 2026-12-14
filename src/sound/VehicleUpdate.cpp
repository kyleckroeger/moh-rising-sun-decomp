// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "SoundQueue.h"

#ifdef DECOMP_COMPARE
extern VehicleMvmtSoundMan s_vehSoundMan;

int VehicleMvmtSoundEvent::UpdateEvent(unsigned int key) {
    VehicleMvmtSoundMan::Iterator it = s_vehSoundMan.FindVehicleMvmtSound(key);
    if (it == s_vehSoundMan.sounds.end()) return 1;
    if (!field_4c) return 0;
    VehicleMvmtSoundEvent &current = *it;
    if (!current.source.node) {
        current.UpdateVehicleSound(1);
        EraseSoundCopy(s_vehSoundMan.sounds, it);
        return 1;
    }
    int flags = 0;
    if ((field_4c & 1) && current.state != state) {
        current.state = state;
        flags = 3;
    }
    if ((field_4c & 2) && current.vehicle != vehicle) {
        current.vehicle = vehicle;
        flags = 3;
    }
    if ((field_4c & 4) && current.mode != mode) {
        if (!current.oneShot) {
            if (current.mode == 2 && mode < 2) flags = 2;
            else if (current.mode < 2 && mode == 2) flags = 1;
        }
        current.mode = mode;
    }
    field_4c = 0;
    if (!current.oneShot) {
        current.UpdateVehicleSound(flags);
        if (current.state == 6) EraseSoundCopy(s_vehSoundMan.sounds, it);
    } else if (!mode) current.PlayOneshotSound();
    return 0;
}
#endif
