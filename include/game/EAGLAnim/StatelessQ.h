// Stateless rotation animation interface.
// Layouts/signatures follow pinned target evidence; member names follow the CC0 nfsmw reference.
// See docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_STATELESSQ_H
#define MOH_STATELESSQ_H
#include "AnimCore.h"
#include "EAGLTransform.h"
namespace EAGLAnim {
class FnStatelessF3;
struct StatelessQ : public AnimMemoryMap {
    static void InitAnimMemoryMap(AnimMemoryMap *);
    AttributeBlock *mAttributeBlock;
    unsigned short *mTimes;
    unsigned char *mBoneIdxs;
    FnStatelessF3 *mF3Ptr;
    unsigned short mNumKeys;
    unsigned char mNumBones, mNumConstBones;
    // Target-derived format helpers.
    unsigned short *GetData() { return reinterpret_cast<unsigned short *>(this + 1); }
    unsigned short *GetFrameData(unsigned short *data, int key) { return data + key * 4 * mNumBones; }
    unsigned short *GetConstData(unsigned short *data) { return data + mNumKeys * 4 * mNumBones; }
    unsigned char *GetConstBoneIdx() { return mBoneIdxs + mNumBones; }
    int GetNumFrames() const {
        if (!mTimes)
            return mNumKeys;
        return mTimes[mNumKeys - 2] + 1;
    }
};
} // namespace EAGLAnim
#endif
