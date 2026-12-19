// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLGCBuffer.h"
#include "EAGLRenderContext.h"

using namespace EAGL;
using namespace EAGLInternal;

inline RenderContextBase::~RenderContextBase() {
    while (privateData->firstViewPort)
        DeleteViewPort(privateData->firstViewPort);
}

RenderContext::~RenderContext() {
    if (RenderContextExtension::gVolatileBuffers[0]) {
        delete (GCBuffer *)RenderContextExtension::gVolatileBuffers[0];
        RenderContextExtension::gVolatileBuffers[0] = 0;
    }
    if (RenderContextExtension::gVolatileBuffers[1]) {
        delete (GCBuffer *)RenderContextExtension::gVolatileBuffers[1];
        RenderContextExtension::gVolatileBuffers[1] = 0;
    }
    if (privateMembers.externalFrameBuffer) {
        EAGLFree(privateMembers.externalFrameBuffer, privateMembers.externalFrameBufferSize);
        privateMembers.externalFrameBuffer = 0;
    }
    if (privateMembers.fifo) {
        EAGLFree(privateMembers.fifo, privateMembers.fifoSize);
        privateMembers.fifo = 0;
    }
    RenderContextPrivate::gFrameBuffersInitialized = 0;
}
