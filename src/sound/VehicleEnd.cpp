// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "SoundQueue.h"

#ifdef DECOMP_COMPARE
extern VehicleMvmtSoundMan s_vehSoundMan;

int VehicleMvmtSoundEvent::EndEvent(unsigned int key) {
    VehicleMvmtSoundMan::Iterator it = s_vehSoundMan.FindVehicleMvmtSound(key);
    if (it == s_vehSoundMan.sounds.end()) return 1;
    g_SoundMan.GetSchedule().RemoveSound((*it).handle);
    EraseSoundCopy(s_vehSoundMan.sounds, it);
    return 0;
}
#endif
