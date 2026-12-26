// Target reconstruction with attributed CC0 nfsmw interface names.
// See docs/Animation.md and src/eagl_anim/NOTICE for evidence and limits.
#ifndef MOH_FN_TURN_BLENDER_H
#define MOH_FN_TURN_BLENDER_H
#pragma interface
#include "AnimCore.h"
#include "Skeleton.h"
#include "FnRunBlender.h"
#include "FnPoseBlender.h"
#include <math.h>
namespace EAGLAnim {
class FnTurnBlender : public FnAnim {
  public:
#include "AnimAllocation.h"
    FnTurnBlender();
    virtual ~FnTurnBlender();
    virtual bool EvalSQT(float, float *, const BoneMask *);
    virtual void Eval(float, float, float *);
    void SetWeight(float);
    virtual bool EvalPhase(float, PhaseValue &);
    virtual bool EvalVel2D(float, float *);
    bool BlendVel(float, float, float *) const;

  private:
    void ComputeAlignQ(const float *, const float *, COORD4 &) const; // Name inferred; see FnTurnBlender.cpp.
    float CycleTime(float, float, float) const;
    int ComputeCycleIdx(float, float, float) const;
    void AlignCycleBeginEnd(int);
    void AlignRootQ(float *) const;
    void AlignVel(float *) const;
    bool BlendBeginFacing(float *) const;
    bool BlendEndFacing(float *) const;
    FnAnim **mAnims;
    FnAnim *mFnAnims[2];
    float mWeight;
    int mNumAnims, mIdx;
    Skeleton *mSkeleton;
    float mCycles[2], mOffsets[2], mFreq, mPrevTime, mOffset;
    int mCycleIdx;
    COORD4 mAlignQ;
    bool mInit;
};
} // namespace EAGLAnim
#endif
