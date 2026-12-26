// Attributed reference names and target-verified storage; see docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_FN_CSIS_EVENT_H
#define MOH_FN_CSIS_EVENT_H
#include "CsisEventChannel.h"
namespace EAGLAnim {
class FnCsisEventChannel : public FnAnimMemoryMap {
  public:
    FnCsisEventChannel() : mCurrentIdx(0), mCurrentTime(0.0f) {
        mType = static_cast<AnimTypeId::Type>(24);
    }
    virtual ~FnCsisEventChannel() {}
    static void operator delete(void *p, unsigned int size) { EAGLInternal::EAGLFree(p, size); }
    virtual void SetAnimMemoryMap(AnimMemoryMap *anim) {
        mpAnim = anim;
        mCurrentIdx = 0;
        mCurrentTime = 0.0f;
    }
    virtual bool EvalEvent(float previousTime, float currentTime, EventHandler **handlers, void *extra) {
        reinterpret_cast<CsisEventChannel *>(mpAnim)->Eval(previousTime, currentTime, mCurrentIdx, mCurrentTime, handlers,
                                             extra);
        return true;
    }
    virtual void Eval(float previousTime, float currentTime, float *handlers) {
        EvalEvent(previousTime, currentTime, reinterpret_cast<EventHandler **>(handlers), 0);
    }

  private:
    int mCurrentIdx;
    float mCurrentTime;
};
} // namespace EAGLAnim
#endif
