// AI-assisted reconstruction of EAGL's render-context base destructor; see docs/Rendering.md.
#pragma implementation "EAGLRenderContextBase.h"
#include "EAGLRenderContext.h"
using namespace EAGL;
RenderContextBase::~RenderContextBase() {
    while (privateData->firstViewPort)
        DeleteViewPort(privateData->firstViewPort);
}
