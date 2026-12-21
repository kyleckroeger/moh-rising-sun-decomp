// Scoped GR8E69 layout and attributed reference names. See docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_EAGLANIM_POSE_ANIM_H
#define MOH_EAGLANIM_POSE_ANIM_H
#pragma interface
#include "AnimCore.h"
namespace EAGLAnim {
struct PoseAnim : public AnimMemoryMap {
    static void InitAnimMemoryMap(AnimMemoryMap *);
    unsigned short mNumKeys;
    unsigned char mPaletteIndex;
    unsigned char unknown_7;
    unsigned char *mPoseIndices;
    unsigned short *mTimes;
};

struct PosePalette {
    float *mPoseData;
    unsigned short *mDofIndices;
    unsigned char mNumPoses, mNumQs, mNumTs;
    unsigned char unknown_b;
};

class PosePaletteBank {
  public:
    const PosePalette *const *GetPalettes() const {
        return reinterpret_cast<const PosePalette *const *>(this + 1);
    }

  private:
    unsigned char unknown_0[8];
};
} // namespace EAGLAnim
#endif
