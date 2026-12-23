// AI-assisted reconstruction; see docs/research/card-interface-lifecycle.md.
#include "RealmcMessageDelivery.h"
extern "C" void MUTEX_lock(void *);
extern "C" void MUTEX_unlock(void *);
namespace Realmc {
Message *GCInterface::GetMessage(int delta) {
    if (mMsgTimer.active) mMsgTimer.elapsed += delta;
    Message *result = 0;
    static GCMessage sMsg;
    sMsg.Reset();
    if (mpNewTaskMsg) {
        MUTEX_lock(mMutex);
        sMsg = *mpNewTaskMsg;
        mpNewTaskMsg = 0;
        result = &sMsg;
        MUTEX_unlock(mMutex);
    }
    return result;
}
}
