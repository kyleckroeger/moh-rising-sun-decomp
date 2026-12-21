// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifndef GAME_EAGL_END_FRAME_H
#define GAME_EAGL_END_FRAME_H
#include "EAGLMaterial.h"
#include "EAGLFrameCycles.h"
#include <dolphin/vi/vifuncs.h>

namespace EAGLInternal {
static inline void FinishFrame(RenderContextPrivate &context) {
    typedef RenderContextPrivate State;
    if (State::gEndFrameProcessed && State::gUseVSyncCallback)
        return;
    State::gDrawsDone = 0;
    State::ReleaseGPBreakPoint();
    if (context.blackFrameCount) {
        --context.blackFrameCount;
        if (!context.blackFrameCount) {
            VISetBlack(0);
            VIFlush();
        }
    }
    unsigned int now = FrameCycles();
    State::gFrameCycles = now - State::gLastCycleCount;
    State::gLastCycleCount = now;
    State::gEndFrameProcessed = 1;
    void *message;
    OSSendMessage(&State::gMessageQueue, &message, 0);
}
}
#endif
