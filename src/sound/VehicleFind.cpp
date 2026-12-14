// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#ifdef DECOMP_COMPARE
VehicleMvmtSoundMan::Iterator VehicleMvmtSoundMan::FindVehicleMvmtSound(unsigned int id) {
    Iterator it(0);
    it = sounds.begin();
    for (; it != sounds.end(); it++)
        if ((*it).id == id) break;
    return it;
}

VehicleMvmtSoundMan::Iterator VehicleMvmtSoundMan::FindVehicleMvmtSoundBySoundHandle(unsigned int handle) {
    Iterator it(0);
    it = sounds.begin();
    for (; it != sounds.end(); it++)
        if ((*it).handle == handle) break;
    return it;
}
#endif
