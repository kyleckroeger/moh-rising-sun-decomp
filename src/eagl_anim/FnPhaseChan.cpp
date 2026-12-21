// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#include "EAGLAnim/FnPhaseChan.h"

namespace EAGLAnim {
void FnPhaseChan::Eval(float, float currTime, float *phaseValue) {
    const PhaseChan *phase = static_cast<PhaseChan *>(mpAnim);
    int end = phase->mNumFrames - 1;
    if (phase->IsCycleAnim()) {
        int periods;
        if (currTime < 0) {
            periods = FloatToInt(currTime / end);
            currTime = end - (currTime - periods * end);
        } else if (currTime > end) {
            float delta = currTime - end;
            periods = FloatToInt(delta / end);
            currTime = delta - periods * end;
        }
    }
    int sample = FloatToInt(currTime) / mSampleRate;
    float u = (currTime - sample * mSampleRate) / mSampleRate;
    *phaseValue = phase->GetAngle(sample);
    if (sample < end / mSampleRate + 1) {
        *phaseValue = (1.0f - u) * *phaseValue + u * phase->GetAngle(sample + 1);
    } else {
        *phaseValue = (1.0f + u) * *phaseValue - u * phase->GetAngle(sample - 1);
    }
}

const PhaseChan *FnPhaseChan::GetPhaseChan() { return static_cast<PhaseChan *>(mpAnim); }

bool FnPhaseChan::GetLength(float &length) const {
    length = static_cast<PhaseChan *>(mpAnim)->mNumFrames;
    return true;
}

void FnPhaseChan::SetAnimMemoryMap(AnimMemoryMap *anim) {
    mpAnim = anim;
    PhaseChan *phase = static_cast<PhaseChan *>(mpAnim);
    mIdx = 0;
    mCurrentFrame = phase->mStartTime;
    mRight = !phase->StartWithRight();
    mSampleRate = phase->GetAngleSampleRate();
}
} // namespace EAGLAnim
