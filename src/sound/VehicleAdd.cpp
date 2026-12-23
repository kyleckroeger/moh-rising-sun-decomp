// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "SoundEventLists.h"

void VehicleMvmtSoundMan::AddVehicleMvmtSound(VehicleMvmtSoundEvent &event) {
    sounds.push_back(event);
}
