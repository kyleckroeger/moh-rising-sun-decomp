// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "SoundEventLists.h"

extern VehicleMvmtSoundMan s_vehSoundMan;

static inline VehicleMvmtSoundMan::Iterator RemoveVehicle(VehicleMvmtSoundMan::Iterator it) {
    return s_vehSoundMan.sounds.erase(it);
}

int VehicleMvmtSoundEvent::UpdateEvent(unsigned int key) {
    VehicleMvmtSoundMan::Iterator it = s_vehSoundMan.FindVehicleMvmtSound(key);
    if (it == s_vehSoundMan.sounds.end()) return 1;
    if (!field_4c) return 0;
    if (!(*it).source.node.Get()) {
        (*it).UpdateVehicleSound(1);
        RemoveVehicle(it);
        return 1;
    }
    int flags = 0;
    if ((field_4c & 1) && (*it).state != state) {
        (*it).state = state;
        flags = 3;
    }
    if ((field_4c & 2) && (*it).vehicle != vehicle) {
        (*it).vehicle = vehicle;
        flags = 3;
    }
    if ((field_4c & 4) && (*it).mode != mode) {
        if (!(*it).oneShot) {
            if ((*it).mode == 2 && mode < 2) flags = 2;
            else if ((*it).mode < 2 && mode == 2) flags = 1;
        }
        (*it).mode = mode;
    }
    field_4c = 0;
    if ((*it).oneShot) {
        if (!mode) (*it).PlayOneshotSound();
    } else {
        (*it).UpdateVehicleSound(flags);
        if ((*it).state == 6) RemoveVehicle(it);
    }
    return 0;
}
