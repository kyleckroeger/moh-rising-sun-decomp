// AI-assisted reconstruction from GR8E69. The whole file; see docs/Animation.md and NOTICE.
#pragma implementation "FnRunBlender.h"
#include <math.h>
#include "EAGLAnim/FnRunBlender.h"
#include "EAGLAnim/ScratchBuffer.h"
#include "EAGLAnim/BlenderMath.h"
#include "EAGLAnim/RawPoseMath.h"

namespace EAGLAnim {
FnRunBlender::~FnRunBlender() {
    if (mFnAnims[0])
        MemoryPoolManager::DeleteFnAnim(mFnAnims[0]);
    if (mFnAnims[1])
        MemoryPoolManager::DeleteFnAnim(mFnAnims[1]);
    if (mFnVelAnims[0])
        MemoryPoolManager::DeleteFnAnim(mFnVelAnims[0]);
    if (mFnVelAnims[1])
        MemoryPoolManager::DeleteFnAnim(mFnVelAnims[1]);
    if (mNumAnims)
        ScratchBuffer::GetScratchBuffer(0).FreeBuffer();
    if (mAnims)
        MemoryPoolManager::DeleteBlock(mAnims);
    if (mPhases)
        MemoryPoolManager::DeleteBlock(mPhases);
    if (mVels)
        MemoryPoolManager::DeleteBlock(mVels);
    if (mSpeed)
        MemoryPoolManager::DeleteBlock(mSpeed);
}

bool FnRunBlender::EvalSQT(float time, float *pose, const BoneMask *) {
    mPrevTime = time;
    if (!mFnAnims[0])
        SetWeight(0);
    time += mOffset;
    float t0 = mFreq * mCycles[0] * time + mAlignFrame[0];
    float t1 = mFreq * mCycles[1] * time + mAlignFrame[1];
    int cycle = ComputeCycleIdx(t0, 0, mPhases[mIdx]->mNumFrames - 1);
    t0 = CycleTime(t0, 0, mPhases[mIdx]->mNumFrames - 1);
    t1 = CycleTime(t1, 0, mPhases[mIdx + 1]->mNumFrames - 1);
    mSkeleton->GetStillPose(pose, 0);
    if (!mFnAnims[0]->EvalSQT(t0, pose, 0))
        return false;
    if (mWeight != 0) {
        float *temp = static_cast<float *>(ScratchBuffer::GetScratchBuffer(0).GetBuffer());
        mSkeleton->GetStillPose(temp, 0);
        if (!mFnAnims[1]->EvalSQT(t1, temp, 0))
            return false;
        FnPoseBlender::Blend(mSkeleton->GetNumBones(), mWeight, pose, temp, pose, 0);
    }
    AlignCycleBeginEnd(cycle);
    AlignRootQ(pose);
    return true;
}

void FnRunBlender::SetWeight(float w) {
    float freq;
    int idx = FloatToInt(w);
    if (idx < 0)
        idx = 0;
    if (idx >= mNumAnims - 1)
        idx = mNumAnims - 2;
    mWeight = w - idx;
    if (idx == mIdx) {
        freq = mFreq;
        mFreq = mWeight / mCycles[1] + (1.0f - mWeight) / mCycles[0];
        mOffset = freq / mFreq * (mPrevTime + mOffset) - mPrevTime;
    } else {
        if (idx == mIdx + 1) {
            MemoryPoolManager::DeleteFnAnim(mFnAnims[0]);
            mFnAnims[0] = mFnAnims[1];
            mFnAnims[1] = MemoryPoolManager::NewFnAnim(const_cast<AnimMemoryMap *>(mAnims[idx + 1]));
        } else if (idx == mIdx - 1) {
            MemoryPoolManager::DeleteFnAnim(mFnAnims[1]);
            mFnAnims[1] = mFnAnims[0];
            mFnAnims[0] = MemoryPoolManager::NewFnAnim(const_cast<AnimMemoryMap *>(mAnims[idx]));
        } else {
            if (mFnAnims[0])
                MemoryPoolManager::DeleteFnAnim(mFnAnims[0]);
            if (mFnAnims[1])
                MemoryPoolManager::DeleteFnAnim(mFnAnims[1]);
            mFnAnims[0] = MemoryPoolManager::NewFnAnim(const_cast<AnimMemoryMap *>(mAnims[idx]));
            mFnAnims[1] = MemoryPoolManager::NewFnAnim(const_cast<AnimMemoryMap *>(mAnims[idx + 1]));
        }
        if (mVels) {
            if (idx == mIdx + 1) {
                MemoryPoolManager::DeleteFnAnim(mFnVelAnims[0]);
                mFnVelAnims[0] = mFnVelAnims[1];
                mFnVelAnims[1] = MemoryPoolManager::NewFnAnim(const_cast<AnimMemoryMap *>(mVels[idx + 1]));
            } else if (idx == mIdx - 1) {
                MemoryPoolManager::DeleteFnAnim(mFnVelAnims[1]);
                mFnVelAnims[1] = mFnVelAnims[0];
                mFnVelAnims[0] = MemoryPoolManager::NewFnAnim(const_cast<AnimMemoryMap *>(mVels[idx]));
            } else {
                if (mFnVelAnims[0])
                    MemoryPoolManager::DeleteFnAnim(mFnVelAnims[0]);
                if (mFnVelAnims[1])
                    MemoryPoolManager::DeleteFnAnim(mFnVelAnims[1]);
                mFnVelAnims[0] = MemoryPoolManager::NewFnAnim(const_cast<AnimMemoryMap *>(mVels[idx]));
                mFnVelAnims[1] = MemoryPoolManager::NewFnAnim(const_cast<AnimMemoryMap *>(mVels[idx + 1]));
            }
        }
        if (mPhases[idx]->StartWithRight())
            mAlignFrame[0] = mPhases[idx]->mStartTime;
        else
            mAlignFrame[0] = mPhases[idx]->mStartTime + mPhases[idx]->mCycles[0];
        mAlignFrame[1] = mPhases[idx + 1]->mStartTime;
        if (!mPhases[idx + 1]->StartWithRight())
            mAlignFrame[1] += mPhases[idx + 1]->mCycles[0];
        mIdx = idx;
        mCycles[0] = (mPhases[mIdx]->mCycles[0] + mPhases[mIdx]->mCycles[1]) * 0.5f;
        mCycles[1] = (mPhases[mIdx + 1]->mCycles[0] + mPhases[mIdx + 1]->mCycles[1]) * 0.5f;
        freq = mFreq;
        mFreq = mWeight / mCycles[1] + (1.0f - mWeight) / mCycles[0];
        mOffset = freq / mFreq * (mPrevTime + mOffset) - mPrevTime;
    }
}

// Stand-in for a function that the original linker dropped: a 0.0f is left between the constants of SetWeight and
// EvalVel2D. What it did is unknown.
float FnRunBlender::UnknownZero() const { return 0; }

// These two calculations are inlined in EvalVel2D. The separate entry points
// below are still called directly by other methods. In the original these were
// probably the methods themselves, inlined by -O3 (see FnTurnBlender.cpp): with
// -finline-functions the ordinary methods give the same code here. Only the
// constants that UnknownZero and the two Facing stand-ins represent are then missing,
// because such small functions go to the end of the file.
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
        AlignDirections(begin, end, q);
        if (mCycleIdx - 1 == cycle) {
            q.y = -q.y;
        }
        MultiplyQ(&mAlignQ.x, &q.x, &result.x);
        mAlignQ = result;
        mCycleIdx = cycle;
    }
}

static inline void Rotate(COORD4 &out, const COORD4 &v, const COORD4 &q) {
    float x2 = q.x + q.x, y2 = q.y + q.y, z2 = q.z + q.z;
    float xx = q.x * x2, yy = q.y * y2, zz = q.z * z2;
    float xy = q.x * y2, xz = q.x * z2, yz = q.y * z2;
    float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
    out.x = v.x * (1.0f - (yy + zz)) + v.y * (xy - wz) + v.z * (xz + wy);
    out.y = v.x * (xy + wz) + v.y * (1.0f - (xx + zz)) + v.z * (yz - wx);
    out.z = v.x * (xz - wy) + v.y * (yz + wx) + v.z * (1.0f - (xx + yy));
    out.w = 1.0f;
}
void FnRunBlender::AlignVel(float *vel) const {
    COORD4 v;
    v.x = vel[0];
    v.y = 0;
    v.z = vel[1];
    v.w = 1;
    COORD4 out;
    Rotate(out, v, mAlignQ);
    vel[0] = out.x;
    vel[1] = out.z;
}

bool FnRunBlender::BlendVel(float t0, float t1, float *vel) const {
    float v0[2], v1[2];
    if (!mFnVelAnims[0]->EvalVel2D(t0, v0))
        return false;
    if (mWeight != 0) {
        if (!mFnVelAnims[1]->EvalVel2D(t1, v1))
            return false;
        float w0 = 1.0f - mWeight;
        vel[0] = mWeight * v1[0] + w0 * v0[0];
        vel[1] = mWeight * v1[1] + w0 * v0[1];
        float len = sqrtf(vel[0] * vel[0] + vel[1] * vel[1]);
        if (len != 0) {
            float len1 = sqrtf(v1[0] * v1[0] + v1[1] * v1[1]);
            float len0 = sqrtf(v0[0] * v0[0] + v0[1] * v0[1]);
            float scale = (mWeight * len1 + w0 * len0) / len;
            vel[0] *= scale;
            vel[1] *= scale;
        }
    } else {
        vel[0] = v0[0];
        vel[1] = v0[1];
    }
    return true;
}

static inline void RotateFacing(COORD4 &out, const COORD4 &v, const COORD4 &q) {
    float x2 = q.x + q.x, y2 = q.y + q.y, z2 = q.z + q.z;
    float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
    float xx = q.x * x2, xy = q.x * y2, xz = q.x * z2;
    float yy = q.y * y2, yz = q.y * z2, zz = q.z * z2;
    out.x = v.x * (1.0f - (yy + zz)) + v.y * (xy - wz) + v.z * (xz + wy);
    out.y = v.x * (xy + wz) + v.y * (1.0f - (xx + zz)) + v.z * (yz - wx);
    out.z = v.x * (xz - wy) + v.y * (yz + wx) + v.z * (1.0f - (xx + yy));
    out.w = 1.0f;
}
bool FnRunBlender::BlendFacing(float t0, float t1, float *f) const {
    float *sqt = static_cast<float *>(ScratchBuffer::GetScratchBuffer(0).GetBuffer());
    if (!mFnAnims[0]->EvalSQT(t0, sqt, 0))
        return false;
    COORD4 q0 = *reinterpret_cast<COORD4 *>(sqt + 4);
    COORD4 q1, q;
    if (mWeight != 0) {
        mSkeleton->GetStillPose(sqt, 0);
        if (!mFnAnims[1]->EvalSQT(t1, sqt, 0))
            return false;
        q1 = *reinterpret_cast<COORD4 *>(sqt + 4);
        FastQuatBlendF4(mWeight, &q0.x, &q1.x, &q.x);
    } else
        q = q0;
    COORD4 v = {0, 1, 0, 1}, out;
    RotateFacing(out, v, q);
    f[0] = out.x;
    f[1] = out.z;
    return true;
}

// Stand-ins for two functions that the original linker dropped. Between the constants of BlendFacing and those of
// ComputeRootQ are a 0.0f and the integer conversion's double: what the calls of BlendFacing in AlignCycleBeginEnd
// need. FnTurnBlender still has functions of these names.
bool FnRunBlender::BlendBeginFacing(float *f) const { return BlendFacing(0, 0, f); }
bool FnRunBlender::BlendEndFacing(float *f) const {
    return BlendFacing(mPhases[mIdx]->mNumFrames - 1, mPhases[mIdx + 1]->mNumFrames - 1, f);
}

void FnRunBlender::ComputeRootQ(float t0, float t1, COORD4 &q) const {
    float *sqt = static_cast<float *>(ScratchBuffer::GetScratchBuffer(0).GetBuffer());
    if (mFnAnims[0]->EvalSQT(t0, sqt, 0)) {
        COORD4 q0 = *reinterpret_cast<COORD4 *>(sqt + 4);
        if (mWeight != 0) {
            mSkeleton->GetStillPose(sqt, 0);
            if (mFnAnims[1]->EvalSQT(t1, sqt, 0)) {
                COORD4 q1 = *reinterpret_cast<COORD4 *>(sqt + 4);
                FastQuatBlendF4(mWeight, &q0.x, &q1.x, &q.x);
            }
        } else
            q = q0;
    }
}

FnRunBlender::FnRunBlender()
    : mAnims(0), mPhases(0), mVels(0), mWeight(0), mNumAnims(0), mIdx(-100), mFreq(1), mPrevTime(0),
      mOffset(0), mCycleIdx(-100), mInit(false), mSpeed(0) {
    mFnAnims[0] = 0;
    mFnAnims[1] = 0;
    mFnVelAnims[0] = 0;
    mFnVelAnims[1] = 0;
    mType = static_cast<AnimTypeId::Type>(8);
}
void FnRunBlender::Eval(float, float time, float *pose) { EvalSQT(time, pose, 0); }
float FnRunBlender::CycleTime(float t, float start, float end) const {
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
int FnRunBlender::ComputeCycleIdx(float t, float start, float end) const {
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
bool FnRunBlender::EvalPhase(float, PhaseValue &) { return false; }
// Stand-ins for two functions that the original linker dropped; only their constants are left. The first has those of
// AlignDirections, as in FnTurnBlender.cpp. The second has the start values of a search for the least and the greatest
// number; what it searched is unknown.
void FnRunBlender::ComputeAlignQ(const float *from, const float *to, COORD4 &q) const { AlignDirections(from, to, q); }
void FnRunBlender::UnknownRange(const float *values, float &least, float &greatest) const {
    least = 9999999.0f;
    greatest = -9999999.0f;
    for (int i = 0; i < mNumAnims; i++) {
        if (values[i] < least)
            least = values[i];
        if (values[i] > greatest)
            greatest = values[i];
    }
}

void FnRunBlender::AlignRootQ(float *sqt) const {
    COORD4 out;
    MultiplyQ(sqt + 4, &mAlignQ.x, &out.x);
    *reinterpret_cast<COORD4 *>(sqt + 4) = out;
}

float FnRunBlender::GetFrequency() const { return mFreq; }
void FnRunBlender::ComputeBeginRootQ(COORD4 &q) const { ComputeRootQ(0, 0, q); }

void FnRunBlender::ComputeEndRootQ(COORD4 &q) const {
    ComputeRootQ(mPhases[mIdx]->mNumFrames - 1, mPhases[mIdx + 1]->mNumFrames - 1, q);
}
} // namespace EAGLAnim
