// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAGLEndFrame.h"

void EAGLInternal::RenderContextPrivate::BreakPtCallback(unsigned int) {
    if (!gUseVSyncCallback) {
        gWaitingForEndFrameToken = 0;
        FinishFrame(EAGL::Device::Get()->GetCurrentRenderContext()->privateMembers);
    } else {
        gDrawsDone = 1;
    }
}
