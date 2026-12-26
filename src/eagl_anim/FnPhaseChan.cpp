// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#include "EAGLAnim/FnPhaseChan.h"

namespace EAGLAnim {
// Stand-in for a function that the original linker dropped, which left its constants before those of Eval: 0.0, the
// integer conversion, GetAngle's 255, 360 and 180, and 0.5. nfsmw declares PhaseChan::FindMatchTime, and
// FnRunBlender::FindMatchTime uses the same 0.0 and 0.5; the body follows the latter.
bool PhaseChan::FindMatchTime(const MatchPhaseInput &input, float &time) const {
    int sampleRate = GetAngleSampleRate();
    int count = (mNumFrames - 1) / sampleRate + 1;
    float angle = input.mAngle, dAngle = input.mDAngle;
    if (input.mSearchLength > 0) {
        int searchSamples = FloatToInt(input.mSearchLength / sampleRate) + 1;
        if (searchSamples < count) {
            count = searchSamples;
        }
    }
    float prev = GetAngle(0);
    float bestDist = angle - prev;
    if (bestDist < 0) {
        bestDist = -bestDist;
    }
    int best = 0;
    for (int i = 1; i < count; i++) {
        float curr = GetAngle(i);
        if (prev <= angle && angle <= curr && (curr - prev) * dAngle >= 0) {
            if (curr - prev != 0) {
                time = ((angle - prev) / (curr - prev) + (i - 1)) * sampleRate;
            } else {
                time = ((i - 1) + 0.5f) * sampleRate;
            }
            return true;
        }
        float dist = angle - curr;
        if (dist < 0) {
            dist = -dist;
        }
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
        prev = curr;
    }
    time = best * sampleRate;
    return true;
}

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
