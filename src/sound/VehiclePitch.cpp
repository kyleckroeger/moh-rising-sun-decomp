// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#ifdef DECOMP_COMPARE
int VehicleMvmtSoundEvent::ComputePitch(float value) {
    float pitch = basePitch;
    float percent = s_pitchAdjustTable[vehicle].percent;
    float reference = s_pitchAdjustTable[vehicle].speed;
    float high = 100.0f + percent, low = 100.0f - percent;
    float maxPitch = pitch * high * 0.01f, minPitch = pitch * low * 0.01f;
    float minSpeed = reference * low * 0.01f, maxSpeed = reference * high * 0.01f;
    float result = (maxPitch - minPitch) * (value - minSpeed) / (maxSpeed - minSpeed) + minPitch;
    if (result > maxPitch) result = maxPitch;
    else if (!(result >= minPitch)) result = minPitch;
    return (int)result;
}
#endif
