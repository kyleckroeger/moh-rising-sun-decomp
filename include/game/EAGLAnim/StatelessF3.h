// Scoped stateless animation interface. See FnStatelessF3Eval.h for the fast path.
// Layouts/signatures follow pinned target evidence; member names follow the CC0 nfsmw reference.
// See docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_STATELESSF3_H
#define MOH_STATELESSF3_H
#include "AnimCore.h"
#include "EAGLTransform.h"
namespace EAGLAnim {
struct StatelessF3 : public AnimMemoryMap {
    struct DofInfo {
        float unknown_0[4];
        float mRange[4];
    };
    static void InitAnimMemoryMap(AnimMemoryMap *);
    AttributeBlock *mAttributeBlock;
    unsigned short *mTimes;
    unsigned short *mDofIdxs;
    unsigned short mNumKeys;
    unsigned char mNumBones, mNumConstBones;
    unsigned char unknown_14[4];
    unsigned short GetNumFrames() const {
        if (!mTimes) {
            return mNumKeys;
        }
        return mTimes[mNumKeys - 2] + 1;
    }
    DofInfo *GetDofInfo() { return reinterpret_cast<DofInfo *>(this + 1); }
    short *GetData() { return reinterpret_cast<short *>(GetDofInfo() + mNumBones); }
    short *GetFrameData(short *data, int frame) { return data + frame * 3 * mNumBones; }
    // The constant vectors follow the signed halfwords, rounded up to a word boundary.
    float *GetConstData(short *data) {
        int components = mNumKeys * 3;
        components *= mNumBones;
        return reinterpret_cast<float *>(((components * 2) + reinterpret_cast<unsigned>(data) + 3) & ~3);
    }
    unsigned short *GetConstBoneIdx() { return mDofIdxs + mNumBones; }
    void UnQuantize(const DofInfo &info, const short *frame, COORD3 &result) const {
        result.x = info.mRange[0] * frame[0];
        result.y = info.mRange[1] * frame[1];
        result.z = info.mRange[2] * frame[2];
    }
};
} // namespace EAGLAnim
#endif
