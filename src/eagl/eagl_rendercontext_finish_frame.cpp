// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifdef DECOMP_COMPARE
#include "EAGLEndFrame.h"

void EAGLInternal::RenderContextPrivate::ProcessEndFrame() {
    FinishFrame(*this);
}

void EAGLInternal::RenderContextPrivate::VSyncCallback(unsigned long) {
    if (gDrawsDone)
        FinishFrame(EAGL::Device::Get()->GetCurrentRenderContext()->privateMembers);
}
#endif
