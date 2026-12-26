// EAGL's rendercontext.cpp for every platform: a render context's list of viewports. See docs/Rendering.md.
#include "EAGLRenderContext.h"

using namespace EAGL;
using namespace EAGLInternal;

int RenderContext::gCurrentFrameNumber = 0;

VerbosityControl RenderContextBase::sVerbosityControl(4);
VerbosityControl RenderContext::sVerbosityControl(3);

ViewPort *RenderContextBase::NewViewPort() {
    ViewPort *viewPort = new ViewPort(this);
    viewPort->privateData.next = privateData->firstViewPort;
    privateData->firstViewPort = viewPort;
    return viewPort;
}

void RenderContextBase::DeleteViewPort(ViewPort *view) {
    // The caller supplies a member of this list.
    if (view == privateData->firstViewPort) {
        privateData->firstViewPort = view->privateData.next;
        delete view;
    } else {
        ViewPort *current = privateData->firstViewPort;
        while (current && current->privateData.next != view)
            current = current->privateData.next;
        ViewPort *removed = current->privateData.next;
        current->privateData.next = removed->privateData.next;
        delete removed;
    }
    if (view == privateData->currentViewPort)
        privateData->currentViewPort = 0;
}

ViewPort *RenderContextBase::GetCurrentViewPort() const {
    return privateData->currentViewPort;
}

void RenderContextPrivateBase::SetCurrentViewPort(ViewPort *viewPort) {
    currentViewPort = viewPort;
}
