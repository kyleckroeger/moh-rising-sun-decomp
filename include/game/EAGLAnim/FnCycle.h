// Attributed CC0 nfsmw interface; target-verified fields. See docs/Animation.md.
#ifndef MOH_FN_CYCLE_H
#define MOH_FN_CYCLE_H
#include "EAGLAnim/AnimCore.h"
namespace EAGLAnim {
class FnCycle : public FnAnim {
    // Before its callers, or the compiler can't inline it there.
    float GetInRangeTime(float t) const {
        int periods;
        if (t < mStartTime) {
            t -= mStartTime;
            periods = FloatToInt(t / mLength);
            return mEndTime - (t - periods * mLength);
        }
        if (t > mEndTime) {
            t -= mEndTime;
            periods = FloatToInt(t / mLength);
            return mStartTime + (t - periods * mLength);
        }
        return t;
    }

  public:
    FnCycle() {
        mType = static_cast<AnimTypeId::Type>(3);
    }
    virtual ~FnCycle() {}
    static void operator delete(void *p, unsigned int size) { EAGLInternal::EAGLFree(p, size); }
    virtual void Eval(float previousTime, float currentTime, float *dofs) {
        mpAnim->Eval(GetInRangeTime(previousTime), GetInRangeTime(currentTime), dofs);
    }
    virtual bool EvalEvent(float previousTime, float currentTime, EventHandler **eventHandlers,
                           void *extraData) {
        return mpAnim->EvalEvent(GetInRangeTime(previousTime), GetInRangeTime(currentTime), eventHandlers,
                                 extraData);
    }
    virtual bool EvalSQT(float time, float *sqt, const BoneMask *mask) {
        return mpAnim->EvalSQT(GetInRangeTime(time), sqt, mask);
    }
    virtual bool EvalPhase(float time, PhaseValue &phase) {
        return mpAnim->EvalPhase(GetInRangeTime(time), phase);
    }

  private:
    float mStartTime, mEndTime, mLength;
    FnAnim *mpAnim;
};
} // namespace EAGLAnim
#endif
