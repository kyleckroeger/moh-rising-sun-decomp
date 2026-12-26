// Attributed reference names and target-verified storage; see docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_FN_RawEventChannel_EVENT_H
#define MOH_FN_RawEventChannel_EVENT_H
#include "RawEventChannel.h"
namespace EAGLAnim {
class FnRawEventChannel : public FnAnimMemoryMap {
  public:
    FnRawEventChannel() : mCurrentIdx(0), mCurrentTime(0.0f) {
        mType = static_cast<AnimTypeId::Type>(1);
    }
    virtual ~FnRawEventChannel() {}
    static void operator delete(void *p, unsigned int size) { EAGLInternal::EAGLFree(p, size); }
    virtual void SetAnimMemoryMap(AnimMemoryMap *anim) {
        mpAnim = anim;
        mCurrentIdx = 0;
        mCurrentTime = 0.0f;
    }
    virtual bool EvalEvent(float previousTime, float currentTime, EventHandler **handlers, void *extra) {
        reinterpret_cast<RawEventChannel *>(mpAnim)->Eval(previousTime, currentTime, mCurrentIdx, mCurrentTime, handlers,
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
