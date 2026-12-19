// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLRenderContext.h"

using namespace EAGL;
using namespace EAGLInternal;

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
