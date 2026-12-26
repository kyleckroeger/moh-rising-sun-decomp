// AI-assisted reconstruction from GR8E69. The whole file; see docs/Animation.md and NOTICE.
#pragma implementation "FnStatelessF3.h"
#include "EAGLAnim/FnStatelessF3.h"

namespace EAGLAnim {
static inline COORD3 &StatelessVector(unsigned int slot, float *sqt) {
    unsigned int byteOffset = sizeof(float) * slot;
    float *out = reinterpret_cast<float *>(byteOffset + reinterpret_cast<unsigned int>(sqt));
    return *reinterpret_cast<COORD3 *>(out);
}

bool FnStatelessF3::EvalSQT(float currTime, float *sqt, const BoneMask *boneMask) {
    if (mUseFPS) {
        currTime *= mFPS;
    }
    StatelessF3 *anim = reinterpret_cast<StatelessF3 *>(mpAnim);
    int floorTime = FloatToInt(currTime);
    int floorKey;
    bool lerpReqd;
    float scale = 0.0f;
    if (!anim->mTimes) {
        if (floorTime < 0) {
            floorKey = 0;
        } else if (floorTime >= anim->mNumKeys) {
            floorKey = anim->mNumKeys - 1;
        } else {
            floorKey = floorTime;
        }
        lerpReqd = currTime != floorTime;
        scale = currTime - floorTime;
        if (floorKey >= anim->mNumKeys - 1) {
            lerpReqd = false;
        }
    } else {
        if (floorTime < anim->mTimes[0]) {
            floorKey = 0;
        } else {
            int timeIndex;
            if (mPrevKey != 0) {
                timeIndex = mPrevKey - 1;
            } else {
                timeIndex = 0;
            }
            if (anim->mTimes[timeIndex] <= floorTime) {
                while (timeIndex < anim->mNumKeys - 2 && anim->mTimes[timeIndex + 1] <= floorTime) {
                    timeIndex++;
                }
            } else {
                while (timeIndex > 0 && anim->mTimes[timeIndex] > floorTime) {
                    timeIndex--;
                }
            }
            floorKey = timeIndex + 1;
        }
        if (floorKey == 0) {
            lerpReqd = currTime != 0.0f;
            if (lerpReqd) {
                scale = currTime / static_cast<float>(anim->mTimes[0]);
            }
        } else {
            float floorKeyTime = static_cast<float>(anim->mTimes[floorKey - 1]);
            lerpReqd = currTime != floorKeyTime;
            if (lerpReqd) {
                scale =
                    (currTime - floorKeyTime) / (static_cast<float>(anim->mTimes[floorKey]) - floorKeyTime);
            }
        }
        if (floorKey >= anim->mNumKeys - 1) {
            lerpReqd = false;
        }
    }
    mPrevKey = floorKey;
    if (!boneMask) {
        StatelessF3::DofInfo *dofInfo = anim->GetDofInfo();
        short *data = anim->GetData();
        short *floorData = anim->GetFrameData(data, floorKey);
        unsigned short *dofIdxs = anim->mDofIdxs;
        int numBones = anim->mNumBones;
        int i;
        if (lerpReqd) {
            short *ceilData = anim->GetFrameData(data, floorKey + 1);
            for (i = 0; i < numBones; i++) {
                COORD3 a, b;
                anim->UnQuantize(dofInfo[i], floorData, a);
                floorData += 3;
                float ax = a.x;
                float ay = a.y;
                float az = a.z;
                anim->UnQuantize(dofInfo[i], ceilData, b);
                ceilData += 3;
                float x = scale * (b.x - ax) + ax;
                float y = scale * (b.y - ay) + ay;
                float z = scale * (b.z - az) + az;
                COORD3 &res = StatelessVector(dofIdxs[i], sqt);
                res.x = x;
                res.y = y;
                res.z = z;
            }
        } else {
            for (i = 0; i < numBones; i++) {
                COORD3 &out = StatelessVector(dofIdxs[i], sqt);
                const float *range = dofInfo[i].mRange;
                out.x = range[0] * (floorData[0]);
                out.y = range[1] * (floorData[1]);
                out.z = range[2] * (floorData[2]);
                floorData += 3;
            }
        }
        if (anim->mNumConstBones) {
            unsigned short *constIndices = anim->GetConstBoneIdx();
            COORD3 *constData = reinterpret_cast<COORD3 *>(anim->GetConstData(data));
            for (i = 0; i < anim->mNumConstBones; i++) {
                COORD3 &result = StatelessVector(constIndices[i], sqt);
                result.x = constData[i].x;
                result.y = constData[i].y;
                result.z = constData[i].z;
            }
        }
    } else {
        return EvalSQTMask(currTime, sqt, boneMask, lerpReqd, floorKey, scale);
    }
    return true;
}
bool FnStatelessF3::EvalSQTMask(float currTime, float *sqt, const BoneMask *boneMask, bool lerpReqd,
                                int floorKey, float scale) {
    if (boneMask != mBoneMask) {
        mBoneMask = boneMask;
    }
    StatelessF3 *anim = reinterpret_cast<StatelessF3 *>(mpAnim);
    StatelessF3::DofInfo *dofInfo = anim->GetDofInfo();
    short *data = anim->GetData();
    short *floorData = anim->GetFrameData(data, floorKey);
    unsigned short *dofIdxs = anim->mDofIdxs;
    int numBones = anim->mNumBones;
    // The target derives the mask indices from animated DOF slots only.
    unsigned char boneIdxs[120];
    int index = 0;
    if (anim->mNumBones) {
        do {
            boneIdxs[index] = dofIdxs[index] / 0xCu;
            index++;
        } while (index < anim->mNumBones);
    }
    // Masked channels advance the input pointers only on a hit.
    int i, dofIdx;
    if (lerpReqd) {
        short *ceilData = anim->GetFrameData(data, floorKey + 1);
        for (i = 0; i < numBones; i++) {
            if (boneMask->GetBone(boneIdxs[i])) {
                COORD3 a, b;
                anim->UnQuantize(dofInfo[i], floorData, a);
                floorData += 3;
                float ax = a.x;
                float ay = a.y;
                float az = a.z;
                anim->UnQuantize(dofInfo[i], ceilData, b);
                ceilData += 3;
                float x = scale * (b.x - ax) + ax;
                float y = scale * (b.y - ay) + ay;
                float z = scale * (b.z - az) + az;
                dofIdx = dofIdxs[i];
                COORD3 &res = StatelessVector(dofIdx, sqt);
                res.x = x;
                res.y = y;
                res.z = z;
            }
        }
    } else {
        for (i = 0; i < numBones; i++) {
            if (boneMask->GetBone(boneIdxs[i])) {
                dofIdx = dofIdxs[i];
                COORD3 &out = StatelessVector(dofIdx, sqt);
                const float *range = dofInfo[i].mRange;
                out.x = range[0] * (floorData[0]);
                out.y = range[1] * (floorData[1]);
                out.z = range[2] * (floorData[2]);
                floorData += 3;
            }
        }
    }
    // The constant pass reuses mask indices from the start of that array.
    if (anim->mNumConstBones) {
        unsigned short *constIndices = anim->GetConstBoneIdx();
        COORD3 *constData = reinterpret_cast<COORD3 *>(anim->GetConstData(data));
        for (i = 0; i < anim->mNumConstBones; i++) {
            if (boneMask->GetBone(boneIdxs[i])) {
                dofIdx = constIndices[i];
                COORD3 &result = StatelessVector(dofIdx, sqt);
                result.x = constData[i].x;
                result.y = constData[i].y;
                result.z = constData[i].z;
            }
        }
    }
    return true;
}
// The caller can reuse its floor key and interpolation scale.
bool FnStatelessF3::EvalSQTfast(float currTime, float *sqt, const BoneMask *boneMask, bool lerpReqd,
                                int floorKey, float scale) {
    mPrevKey = floorKey;
    if (!boneMask) {
        StatelessF3 *anim = reinterpret_cast<StatelessF3 *>(mpAnim);
        StatelessF3::DofInfo *dofInfo = anim->GetDofInfo();
        short *data = anim->GetData();
        short *floorData = anim->GetFrameData(data, floorKey);
        unsigned short *dofIdxs = anim->mDofIdxs;
        int numBones = anim->mNumBones;
        int i;
        if (lerpReqd) {
            short *ceilData = anim->GetFrameData(data, floorKey + 1);
            for (i = 0; i < numBones; i++) {
                COORD3 a, b;
                anim->UnQuantize(dofInfo[i], floorData, a);
                floorData += 3;
                float ax = a.x;
                float ay = a.y;
                float az = a.z;
                anim->UnQuantize(dofInfo[i], ceilData, b);
                ceilData += 3;
                float x = scale * (b.x - ax) + ax;
                float y = scale * (b.y - ay) + ay;
                float z = scale * (b.z - az) + az;
                COORD3 &res = StatelessVector(dofIdxs[i], sqt);
                res.x = x;
                res.y = y;
                res.z = z;
            }
        } else {
            for (i = 0; i < numBones; i++) {
                COORD3 &out = StatelessVector(dofIdxs[i], sqt);
                const float *range = dofInfo[i].mRange;
                out.x = range[0] * (floorData[0]);
                out.y = range[1] * (floorData[1]);
                out.z = range[2] * (floorData[2]);
                floorData += 3;
            }
        }
        if (anim->mNumConstBones) {
            unsigned short *constIndices = anim->GetConstBoneIdx();
            COORD3 *constData = reinterpret_cast<COORD3 *>(anim->GetConstData(data));
            for (i = 0; i < anim->mNumConstBones; i++) {
                COORD3 &result = StatelessVector(constIndices[i], sqt);
                result.x = constData[i].x;
                result.y = constData[i].y;
                result.z = constData[i].z;
            }
        }
    } else {
        return EvalSQTMask(currTime, sqt, boneMask, lerpReqd, floorKey, scale);
    }
    return true;
}
} // namespace EAGLAnim
