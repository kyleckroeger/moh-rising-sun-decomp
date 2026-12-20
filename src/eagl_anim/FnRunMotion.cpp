// Reconstructed from the pinned GR8E69 target; reference names follow the CC0
// dbalatoni13/nfsmw EAGL4Anim headers. See docs/Animation.md.
#include "EAGLAnim/BlenderMath.h"
#include "EAGLAnim/FnRunBlender.h"
#include <math.h>

namespace EAGLAnim {
// These two calculations are inlined in EvalVel2D. The separate entry points
// in FnRunControl.cpp are still called directly by other methods.
namespace RunCycle {
static inline float CycleTime(float t, float start, float end) {
    float length = end - start;
    int periods;
    float delta;
    if (t < start) {
        delta = start - t;
        periods = FloatToInt(delta / length);
        return end - (delta - periods * length);
    } else if (t >= end) {
        delta = t - end;
        periods = FloatToInt(delta / length);
        return start + (delta - periods * length);
    }
    return t;
}
static inline int ComputeCycleIdx(float t, float start, float end) {
    float length = end - start;
    if (t < start) {
        t = start - t;
        return FloatToInt(t / length);
    }
    if (t >= end) {
        t -= end;
        return FloatToInt(t / length) + 1;
    }
    return 0;
}
} // namespace RunCycle

bool FnRunBlender::EvalVel2D(float time, float *vel) {
    mPrevTime = time;
    if (mVels) {
        if (!mFnVelAnims[0]) {
            SetWeight(0);
        }
        time += mOffset;
        float t0 = mFreq * mCycles[0] * time + mAlignFrame[0];
        float t1 = mFreq * mCycles[1] * time + mAlignFrame[1];
        int cycle = RunCycle::ComputeCycleIdx(t0, 0, mPhases[mIdx]->mNumFrames - 1);
        t0 = RunCycle::CycleTime(t0, 0, mPhases[mIdx]->mNumFrames - 1);
        t1 = RunCycle::CycleTime(t1, 0, mPhases[mIdx + 1]->mNumFrames - 1);
        if (!BlendVel(t0, t1, vel)) {
            return false;
        }
        AlignCycleBeginEnd(cycle);
        AlignVel(vel);
        return true;
    } else {
        return false;
    }
}

bool FnRunBlender::FindMatchTime(const MatchPhaseInput &input, float &time) const {
    int count = FloatToInt((mCycles[0] + mWeight * (mCycles[1] - mCycles[0])) * 2);
    float angle = input.mAngle, dAngle = input.mDAngle;
    int sampleRate = 1;
    PhaseValue value;
    value.mAngle = 0;
    float searchSamples = input.mSearchLength / sampleRate;
    if (searchSamples > 0 && searchSamples < count) {
        count = FloatToInt(searchSamples) + 1;
    }
    const_cast<FnRunBlender *>(this)->EvalPhase(0, value);
    float prev = value.mAngle;
    float bestDist = angle - prev;
    if (bestDist < 0) {
        bestDist = -bestDist;
    }
    int best = 0;
    for (int i = 1; i < count; i++) {
        const_cast<FnRunBlender *>(this)->EvalPhase(i, value);
        float curr = value.mAngle;
        if (prev <= angle && angle <= curr && (curr - prev) * dAngle >= 0) {
            if (curr - prev != 0) {
                time = ((angle - prev) / (curr - prev) + (i - 1)) * sampleRate;
            } else {
                time = ((i - 1) + 0.5f) * sampleRate;
            }
            return true;
        }
        float dist = angle - value.mAngle;
        if (dist < 0) {
            dist = -dist;
        }
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
        prev = curr;
    }
    time = best;
    return true;
}

// Only four bytes remain before AlignVel begins its own constant pool.
static const float half[1] __attribute__((section(".rodata.half"))) = {0.5f};

static inline void ComputeAlignQ(float *v1, float *v2, COORD4 &q) {
    float dot = v1[0] * v2[0] + v1[1] * v2[1];
    float len1 = sqrtf(v1[0] * v1[0] + v1[1] * v1[1]);
    float len2 = sqrtf(v2[0] * v2[0] + v2[1] * v2[1]);
    float cosHalfSquared = (dot / (len1 * len2) + 1.0f) * half[0];
    q.x = 0;
    q.y = sqrtf(1.0f - cosHalfSquared);
    q.z = 0;
    q.w = sqrtf(cosHalfSquared);
    if (v1[0] * v2[1] - v1[1] * v2[0] > 0) {
        q.y = -q.y;
    }
}

void FnRunBlender::AlignCycleBeginEnd(int cycle) {
    if (!mInit) {
        mCycleIdx = -1;
        mAlignQ.x = 0;
        mAlignQ.y = 0;
        mAlignQ.z = 0;
        mAlignQ.w = 1;
        mInit = true;
    } else if (mCycleIdx != cycle) {
        COORD4 q, result;
        float begin[2], end[2];
        BlendFacing(0, 0, begin);
        BlendFacing(mPhases[mIdx]->mNumFrames - 1, mPhases[mIdx + 1]->mNumFrames - 1, end);
        ComputeAlignQ(begin, end, q);
        if (mCycleIdx - 1 == cycle) {
            q.y = -q.y;
        }
        MultiplyQ(&mAlignQ.x, &q.x, &result.x);
        mAlignQ = result;
        mCycleIdx = cycle;
    }
}
} // namespace EAGLAnim
