// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLGCBuffer.h"
#include "EAGLMaterial.h"
#include "EAGLProfiler.h"
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/mtx.h>

using namespace EAGL;
using namespace EAGLInternal;

void RenderContext::EndFrame() {
    Profiler::ProcessProfile();
    if (privateMembers.motionBlurTAR) {
        if (privateMembers.motionBlurAmount > 0.0f) {
            if (privateMembers.motionBlurReady)
                privateMembers.DrawMotionBlurPoly();
            unsigned short w = ShapeHeader(privateMembers.motionBlurTAR->GetShape()).width;
            unsigned short h = ShapeHeader(privateMembers.motionBlurTAR->GetShape()).height;
            extensionData.SetEFBCopy(0, 0, (unsigned short)privateMembers.width, (unsigned short)privateMembers.height,
                                     w, h, GX_TF_RGB565, privateMembers.motionBlurHalfSize ? 1 : 0);
            extensionData.GetEFBAsTAR(privateMembers.motionBlurTAR, false, false, false);
            if (!privateMembers.blackFrameCount)
                privateMembers.motionBlurReady = 1;
        } else {
            privateMembers.motionBlurReady = 0;
        }
    } else {
        privateMembers.motionBlurReady = 0;
    }

    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    RenderContextPrivate::gUseVSyncCallback = privateMembers.syncToVBL;
    void *message;
    OSReceiveMessage(&RenderContextPrivate::gMessageQueue, &message, 1);
    RenderContextPrivate::gEndFrameProcessed = 0;
    RenderContextPrivate::gWaitingForEndFrameToken = 1;
    GXSetDrawSync(0x8000);
    RenderContextPrivate::SetGPBreakPoint(0, RenderContextPrivate::BreakPtCallback);
    GXCopyDisp(privateMembers.externalFrameBuffer, RenderContextExtension::gDoScreenClear);
    GXFlush();
    RenderContextExtension::gCurrentVolatileBuffer ^= 1;
    GCBuffer *buffer = (GCBuffer *)RenderContextExtension::GetCurrentVolatileBuffer();
    int size = buffer->current - buffer->start;
    if (size > buffer->highWater)
        buffer->highWater = size;
    buffer->current = buffer->start;
    RenderContextPrivate::gBeginEndNestLevel--;
    ++gCurrentFrameNumber;
}
