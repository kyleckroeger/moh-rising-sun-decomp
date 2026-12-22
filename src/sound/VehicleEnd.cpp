// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "SoundEventLists.h"

extern VehicleMvmtSoundMan s_vehSoundMan;

static inline VehicleMvmtSoundMan::Iterator RemoveVehicle(VehicleMvmtSoundMan::Iterator it) {
    return s_vehSoundMan.sounds.erase(it);
}

int VehicleMvmtSoundEvent::EndEvent(unsigned int key) {
    VehicleMvmtSoundMan::Iterator it = s_vehSoundMan.FindVehicleMvmtSound(key);
    if (it == s_vehSoundMan.sounds.end()) return 1;
    g_SoundMan.GetSchedule().RemoveSound((*it).handle);
    RemoveVehicle(it);
    return 0;
}
