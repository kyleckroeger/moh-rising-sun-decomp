// GR8E69 layout and attributed reference names. See docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_EAGLANIM_FN_POSEANIM_H
#define MOH_EAGLANIM_FN_POSEANIM_H
#pragma interface
#include "PoseAnim.h"
namespace EAGLAnim {
class FnPoseAnim : public FnAnimMemoryMap {
  public:
#include "AnimAllocation.h"
    FnPoseAnim();
    virtual bool EvalPose(float, const PosePaletteBank *, float *);
    virtual unsigned short GetTargetCheckSum() const;
    virtual void SetAnimMemoryMap(AnimMemoryMap *);
    virtual bool GetLength(float &) const;

  private:
    unsigned short mPrevKey;
};
} // namespace EAGLAnim
#endif
