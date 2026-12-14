// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

extern int s_iNumVehicle, s_iNumVehicleState;

int VehicleMvmtSoundEvent::CheckValidInputs() {
    ISceneNode *object = source.node.Get();
    if (vehicle >= s_iNumVehicle || vehicle >= s_iNumPitchAdjust ||
        state >= s_iNumVehicleState || g_SoundMan.soundZone >= 100 || object == 0)
        return 0;
    return 1;
}
