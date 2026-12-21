// AI-assisted GR8E69 reconstruction. See docs/Animation.md and src/eagl_anim/NOTICE.
#pragma interface
#ifndef GAME_FN_STATELESS_F3_EVAL_H
#define GAME_FN_STATELESS_F3_EVAL_H
#include "FnStatelessF3.h"
namespace EAGLAnim {
static inline COORD3 &StatelessVector(unsigned int slot, float *sqt) {
    unsigned int byteOffset = sizeof(float) * slot;
    float *out = reinterpret_cast<float *>(byteOffset + reinterpret_cast<unsigned int>(sqt));
    return *reinterpret_cast<COORD3 *>(out);
}
// The caller can reuse its floor key and interpolation scale.
inline bool FnStatelessF3::EvalSQTfast(float currTime, float *sqt, const BoneMask *boneMask, bool lerpReqd,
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
#endif
