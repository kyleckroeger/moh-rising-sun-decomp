// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

float GetStaticObjSpeed(CStaticObject *);

float VehicleMvmtSoundEvent::GetObjSpeed() const {
    return GetStaticObjSpeed(source.node->AsStaticObject()) * 67.0f;
}
