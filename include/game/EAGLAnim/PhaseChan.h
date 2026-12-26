// AI-assisted reconstruction with attributed reference names; see docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_PHASECHAN_H
#define MOH_PHASECHAN_H
#pragma interface
#include "AnimCore.h"
namespace EAGLAnim {
// Phase search fields verified in FnRunBlender::FindMatchTime. Names from CC0 nfsmw.
class MatchPhaseInput {
  public:
    float mAngle, mDAngle, mSearchLength;
};
class PhaseValue {
  public:
    float mAngle;
};

// Twelve-byte observed header, followed by format payload. Names from CC0 nfsmw.
struct PhaseChan : public AnimMemoryMap {
    bool StartWithRight() const { return (mFlag & 1) != 0; }
    bool IsCycleAnim() const { return (mFlag & 2) != 0; }
    const unsigned char *GetAngles() const {
        int count = mNumCycles > 1 ? mNumCycles : 2;
        return reinterpret_cast<const unsigned char *>(this) + (10 + count);
    }
    float GetAngle(int i) const { return (GetAngles()[i] / 255.0f) * 360.0f - 180.0f; }
    int GetAngleSampleRate() const {
        if (mFlag & 8)
            return 1;
        if (mFlag & 16)
            return 2;
        if (mFlag & 32)
            return 4;
        if (mFlag & 64)
            return 8;
        return 1;
    }
    bool FindMatchTime(const MatchPhaseInput &, float &) const;
    unsigned short mNumFrames, mStartTime;
    unsigned char mFlag, mNumCycles, mCycles[2];
};
} // namespace EAGLAnim
#endif
