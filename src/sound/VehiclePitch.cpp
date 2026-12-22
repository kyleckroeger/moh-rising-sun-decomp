// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

int VehicleMvmtSoundEvent::ComputePitch(float value) {
    float pitch = basePitch;
    float percent = s_pitchAdjustTable[vehicle].percent;
    float reference = s_pitchAdjustTable[vehicle].speed;
    float minPitch = pitch * (100.0f - percent) * 0.01f;
    float maxPitch = pitch * (100.0f + percent) * 0.01f;
    float minSpeed = reference * (100.0f - percent) * 0.01f;
    float maxSpeed = reference * (100.0f + percent) * 0.01f;
    float result = (maxPitch - minPitch) * (value - minSpeed) / (maxSpeed - minSpeed) + minPitch;
    if (!(result > maxPitch)) {
        if (!(result >= minPitch)) result = minPitch;
        return (int)result;
    }
    return (int)maxPitch;
}
