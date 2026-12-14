// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "SoundQueue.h"

#ifdef DECOMP_COMPARE
void VehicleMvmtSoundMan::AddVehicleMvmtSound(VehicleMvmtSoundEvent &event) {
    AppendSoundCopy(sounds, event);
}
#endif
