// GR8E69 layout and attributed reference names. See docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_EAGLANIM_FN_PHASECHAN_H
#define MOH_EAGLANIM_FN_PHASECHAN_H
#pragma interface
#include "PhaseChan.h"
namespace EAGLAnim {
class FnPhaseChan : public FnAnimMemoryMap {
  public:
    FnPhaseChan();
#include "AnimAllocation.h"
    virtual void Eval(float, float, float *);
    virtual const PhaseChan *GetPhaseChan();
    virtual bool GetLength(float &) const;
    virtual void SetAnimMemoryMap(AnimMemoryMap *);

  private:
    unsigned short mIdx, mCurrentFrame;
    bool mRight;
    unsigned char mSampleRate;
};
} // namespace EAGLAnim
#endif
