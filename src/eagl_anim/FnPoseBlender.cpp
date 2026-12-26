// AI-assisted reconstruction from GR8E69. The whole file; see docs/Animation.md and NOTICE.
#include "EAGLAnim/FnPoseBlender.h"
#include "EAGLAnim/RawPoseMath.h"

namespace EAGLAnim {
// Stand-ins for six functions that the original linker dropped, two here and four before EvalSQT. Each has left a 0.0f
// and a 1.0f, the constants of FastQuatBlendF4. They stand where the compiler
// writes functions that are too large for -O3 to inline (see FnTurnBlender.cpp). What else they did is unknown.
void FnPoseBlender::UnknownBlend1(float w, const float *a, const float *b, float *out) { FastQuatBlendF4(w, a, b, out); }
void FnPoseBlender::UnknownBlend2(float w, const float *a, const float *b, float *out) { FastQuatBlendF4(w, a, b, out); }

void FnPoseBlender::Blend(int numBones, float w, const float *pose0, const float *pose1, float *result,
                          const BoneMask *mask) {
    int i;
    if (!mask) {
        int j = 0;
        for (i = 0; i < numBones; i++) {
            j += 4;
            FastQuatBlendF4(w, pose0 + j, pose1 + j, result + j);
            j += 4;
            LinearBlendF3(w, pose0 + j, pose1 + j, result + j);
            j += 4;
        }
    } else {
        int j = 0;
        for (i = 0; i < numBones; i++) {
            j += 4;
            if (mask->GetBone(i)) {
                FastQuatBlendF4(w, pose0 + j, pose1 + j, result + j);
                j += 4;
                LinearBlendF3(w, pose0 + j, pose1 + j, result + j);
                j += 4;
            } else
                j += 8;
        }
    }
}

inline void FnPoseBlender::AlignRoot(float *p) {
    EAGL::Transform mat;
    COORD4 q, t;
    mat.BuildSQT(p[0], p[1], p[2], p[4], p[5], p[6], p[7], p[8], p[9], p[10]);
    mat.PostMult(mAlignMatrix);
    mat.ExtractQuatTrans(&q, &t);
    p[4] = q.x;
    p[5] = q.y;
    p[6] = q.z;
    p[7] = q.w;
    p[8] = t.x;
    p[9] = t.y;
    p[10] = t.z;
}

inline void FnPoseBlender::BlendRoot(int i, float w, float *output) {
    float *p = mPose[1] + i * 12;
    AlignRoot(p);
    // The target adds the unscaled bone index here.
    LinearBlendF3(w, mPose[0] + mAlignRootBoneIdx + 8, mPose[1] + mAlignRootBoneIdx + 8,
                  output + mAlignRootBoneIdx + 8);
}

inline void FnPoseBlender::BlendRotation(int i, float w, float *output) {
    int quatOffset = i * 12 + 4;
    FastQuatBlendF4(w, mPose[0] + quatOffset, mPose[1] + quatOffset, output + quatOffset);
}

void FnPoseBlender::UnknownBlend3(float w, const float *a, const float *b, float *out) { FastQuatBlendF4(w, a, b, out); }
void FnPoseBlender::UnknownBlend4(float w, const float *a, const float *b, float *out) { FastQuatBlendF4(w, a, b, out); }
void FnPoseBlender::UnknownBlend5(float w, const float *a, const float *b, float *out) { FastQuatBlendF4(w, a, b, out); }
void FnPoseBlender::UnknownBlend6(float w, const float *a, const float *b, float *out) { FastQuatBlendF4(w, a, b, out); }

bool FnPoseBlender::EvalSQT(float currentTime, float *output, const BoneMask *mask) {
    int i;
    if (currentTime <= mStartTransTime) {
        if (!mAnim[0]->EvalSQT(currentTime - mTimeOffset[0], output, mask)) {
            return false;
        }
    } else if (currentTime >= mEndTransTime) {
        if (!mAnim[1]->EvalSQT(currentTime - mTimeOffset[1], output, mask)) {
            return false;
        }
        if (mAlignRootBoneIdx >= 0 && (!mask || mask->GetBone(mAlignRootBoneIdx))) {
            float *p = output + 12 * mAlignRootBoneIdx;
            AlignRoot(p);
        }
    } else {
        float w = (currentTime - mStartTransTime) / mDuration;
        if (mResetBuffers[0]) {
            mSkeleton->GetStillPose(mPose[0], mask);
        }
        if (mResetBuffers[1]) {
            mSkeleton->GetStillPose(mPose[1], mask);
        }
        if (!mAnim[0]->EvalSQT(currentTime - mTimeOffset[0], mPose[0], mask)) {
            return false;
        }
        if (!mAnim[1]->EvalSQT(currentTime - mTimeOffset[1], mPose[1], mask)) {
            return false;
        }
        if (!mask) {
            if (mAlignRootBoneIdx >= 0) {
                for (i = mSkeleton->GetNumBones() - 1; i >= 0; i--) {
                    if (i == mAlignRootBoneIdx) {
                        BlendRoot(i, w, output);
                    }
                    BlendRotation(i, w, output);
                }
            } else {
                for (i = mSkeleton->GetNumBones() - 1; i >= 0; i--) {
                    BlendRotation(i, w, output);
                }
                LinearBlendF3(w, mPose[0] + 8, mPose[1] + 8, output + 8);
            }
        } else {
            if (mAlignRootBoneIdx >= 0) {
                for (i = mSkeleton->GetNumBones() - 1; i >= 0; i--) {
                    if (mask->GetBone(i)) {
                        if (i == mAlignRootBoneIdx) {
                            BlendRoot(i, w, output);
                        }
                        BlendRotation(i, w, output);
                    }
                }
            } else {
                for (i = mSkeleton->GetNumBones() - 1; i >= 0; i--) {
                    if (mask->GetBone(i)) {
                        BlendRotation(i, w, output);
                    }
                }
                if (mask->GetBone(0)) {
                    LinearBlendF3(w, mPose[0] + 8, mPose[1] + 8, output + 8);
                }
            }
        }
    }
    return true;
}

void FnPoseBlender::Eval(float previousTime, float currentTime, float *output) {
    if (currentTime <= mStartTransTime) {
        mAnim[0]->Eval(previousTime - mTimeOffset[0], currentTime - mTimeOffset[0], output);
    } else if (currentTime >= mEndTransTime) {
        mAnim[1]->Eval(previousTime - mTimeOffset[1], currentTime - mTimeOffset[1], output);
        if (mAlignRootBoneIdx >= 0) {
            float *p = output + 12 * mAlignRootBoneIdx;
            AlignRoot(p);
        }
    } else {
        float w = (currentTime - mStartTransTime) / mDuration;
        if (mResetBuffers[0]) {
            mSkeleton->GetStillPose(mPose[0], 0);
        }
        if (mResetBuffers[1]) {
            mSkeleton->GetStillPose(mPose[1], 0);
        }
        mAnim[0]->Eval(previousTime - mTimeOffset[0], currentTime - mTimeOffset[0], mPose[0]);
        mAnim[1]->Eval(previousTime - mTimeOffset[1], currentTime - mTimeOffset[1], mPose[1]);
        if (mAlignRootBoneIdx >= 0) {
            for (int i = mSkeleton->GetNumBones() - 1; i >= 0; i--) {
                if (i == mAlignRootBoneIdx) {
                    BlendRoot(i, w, output);
                }
                BlendRotation(i, w, output);
            }
        } else {
            for (int i = mSkeleton->GetNumBones() * 12 - 8; i > 3; i -= 12) {
                FastQuatBlendF4(w, mPose[0] + i, mPose[1] + i, output + i);
            }
            LinearBlendF3(w, mPose[0] + 8, mPose[1] + 8, output + 8);
        }
    }
}

FnPoseBlender::~FnPoseBlender() {}

void FnPoseBlender::operator delete(void *ptr, unsigned int size) {
    EAGLInternal::EAGLFree(ptr, size);
}
} // namespace EAGLAnim
