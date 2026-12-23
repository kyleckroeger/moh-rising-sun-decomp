// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

VehicleMvmtSoundMan::Iterator VehicleMvmtSoundMan::FindVehicleMvmtSound(unsigned int id) {
    Iterator it(0);
    it = sounds.begin();
    while (it != sounds.end()) {
        if ((*it).id != id)
            it++;
        else
            break;
    }
    return it;
}

VehicleMvmtSoundMan::Iterator VehicleMvmtSoundMan::FindVehicleMvmtSoundBySoundHandle(unsigned int handle) {
    Iterator it(0);
    it = sounds.begin();
    while (it != sounds.end()) {
        if ((*it).handle != handle)
            it++;
        else
            break;
    }
    return it;
}
