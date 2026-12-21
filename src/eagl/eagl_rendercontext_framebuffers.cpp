// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAGLRenderContext.h"
#include "EAGLGCBuffer.h"
#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXFifo.h>
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/vi/vifuncs.h>
#include <dolphin/os/OSCache.h>

extern "C" void OSPanic(const char *, int, const char *, ...);
extern "C" void MEM_fill(void *, int, int);

using namespace EAGL;
using namespace EAGLInternal;
typedef RenderContextPrivate Private;
typedef RenderContextExtension Extension;

static const char bufferName[24] __attribute__((section(".rodata.bufferName"))) = "EAGL::GCBuffer::mbegin";
static const char ntsc[12] __attribute__((section(".rodata.ntsc"))) = "VI_NTSC\n";

static inline int AllocateVolatileBuffer(GCBuffer *b, unsigned int size) {
    if (b->start) {
        delete[] b->start;
        b->size = 0;
        b->current = 0;
        b->start = 0;
    }
    b->start = (char *)EAGLMalloc(size, bufferName);
    b->current = b->start;
    if (!b->start) {
        b->size = 0;
        return 0;
    }
    b->size = size;
    return 1;
}

int RenderContext::SetupFrameBuffers() {
    unsigned short overscan = 0;
    if (!Private::gRenderMode) {
        switch (VIGetTvFormat()) {
        case 0:
            PrintMessage(0, ntsc);
            privateMembers.renderMode = &GXNtsc480IntDf;
            overscan = 16;
            break;
        case 1:
            PrintMessage(0, "VI_PAL\n");
            privateMembers.renderMode = &GXPal528IntDf;
            break;
        case 2:
            PrintMessage(0, "VI_MPAL\n");
            privateMembers.renderMode = &GXMpal480IntDf;
            overscan = 16;
            break;
        default:
            OSPanic("rendercontext.cpp", 1135, "Invalid TV format\n");
        }
    } else {
        privateMembers.adjustedMode = *Private::gRenderMode;
        privateMembers.renderMode = Private::gRenderMode;
        overscan = Private::gOverScanYAdjust;
    }
    GXAdjustForOverscan(privateMembers.renderMode, &privateMembers.adjustedMode, 0, overscan);
    privateMembers.renderMode = &privateMembers.adjustedMode;
    VISetBlack(1);
    privateMembers.blackFrameCount = 1;

    unsigned short width = (int)privateMembers.width;
    unsigned short height = (int)privateMembers.height;
    if (privateMembers.viX != -1)
        privateMembers.renderMode->viWidth = privateMembers.viX;
    if (privateMembers.viY != -1)
        privateMembers.renderMode->viHeight = privateMembers.renderMode->xfbHeight = privateMembers.viY;
    if (privateMembers.viXOrigin != -1)
        privateMembers.renderMode->viXOrigin = privateMembers.viXOrigin;
    if (privateMembers.viYOrigin != -1)
        privateMembers.renderMode->viYOrigin = privateMembers.viYOrigin;

    if (width > privateMembers.renderMode->viWidth)
        OSPanic("rendercontext.cpp", 1185, "Error : Width of frame buffer set by RenderContext::SetSize() must not exceed the width of the VI.\n");
    privateMembers.renderMode->fbWidth = width;
    if (height > privateMembers.renderMode->xfbHeight)
        OSPanic("rendercontext.cpp", 1195, "Error : Height of frame buffer set by RenderContest::SetSize() must be less than the external frame buffer height.\n");
    if (height < 128)
        OSPanic("rendercontext.cpp", 1202, "Error : The height of the frame buffer must be a minimum of 128 pixels\n");
    if (height & 1)
        OSPanic("rendercontext.cpp", 1208, "Error : The height of the frame buffer must a multiple of 2 (i.e. an even number)\n");
    privateMembers.renderMode->efbHeight = height;

    unsigned int size = ((privateMembers.renderMode->fbWidth + 15) & 0xfff0) *
                        privateMembers.renderMode->xfbHeight * 2;
    if (privateMembers.externalFrameBuffer && size > privateMembers.externalFrameBufferSize) {
        EAGLFree(privateMembers.externalFrameBuffer, privateMembers.externalFrameBufferSize);
        privateMembers.externalFrameBuffer = 0;
    }
    if (!privateMembers.externalFrameBuffer) {
        privateMembers.externalFrameBuffer = EAGLMalloc(size, "FrameBuffer");
        MEM_fill(privateMembers.externalFrameBuffer, 0x10801080, size);
        DCStoreRange(privateMembers.externalFrameBuffer, size);
        privateMembers.externalFrameBufferSize = size;
    }
    VIConfigure(privateMembers.renderMode);

    if (!Private::gFrameBuffersInitialized) {
        privateMembers.fifo = EAGLMalloc(privateMembers.fifoSize, "FIFO");
        DCInvalidateRange(privateMembers.fifo, privateMembers.fifoSize);
        privateMembers.fifoObject = GXInit(privateMembers.fifo, privateMembers.fifoSize);
        GXSetMisc(GX_MT_XF_FLUSH, 8);
        GXSetDispCopyGamma((GXGamma)extensionData.unknown_24);
        PrintMessage(0, "Using a double buffered volatile buffer of size %i each\n", Extension::gVolatileBufferSize);
        if (!Extension::gVolatileBuffers[0]) {
            Extension::gVolatileBuffers[0] = new GCBuffer("Volatile buffer overflow.");
            if (!AllocateVolatileBuffer((GCBuffer *)Extension::gVolatileBuffers[0], Extension::gVolatileBufferSize)) {
                PrintMessage(0, "RenderContext::SetupFrameBuffers() - Could not allocate a GCBuffer of size %d for volatile data\n", Extension::gVolatileBufferSize);
                OSPanic("rendercontext.cpp", 1275, "");
            }
            Extension::gVolatileBuffers[1] = new GCBuffer("Volatile buffer overflow.");
            if (!AllocateVolatileBuffer((GCBuffer *)Extension::gVolatileBuffers[1], Extension::gVolatileBufferSize)) {
                PrintMessage(0, "RenderContext::SetupFrameBuffers() - Could not allocate a second GCBuffer of size %d for volatile data\n", Extension::gVolatileBufferSize);
                OSPanic("rendercontext.cpp", 1284, "");
            }
        }
        GCBuffer *buffer = (GCBuffer *)Extension::gVolatileBuffers[Extension::gCurrentVolatileBuffer];
        int used = buffer->current - buffer->start;
        if (used > buffer->highWater)
            buffer->highWater = used;
        buffer->current = buffer->start;

        GXColor clear = {0, 0, 0, 0};
        GXSetCopyClear(clear, 0xffffff);
        VISetPostRetraceCallback(Private::VSyncCallback);
        GXSetDrawSyncCallback(Private::ReceiveToken);
        GXSetBreakPtCallback(Private::ProcessGPBreakPoint);
        if (!Private::gVSyncCallbackRefCount) {
            OSInitMessageQueue(&Private::gMessageQueue, Private::gMessages, 1);
            void *message;
            OSSendMessage(&Private::gMessageQueue, &message, 0);
        }
        ++Private::gVSyncCallbackRefCount;
    }

    GXSetViewport(0, 0, privateMembers.renderMode->fbWidth, privateMembers.renderMode->xfbHeight, 0, 1);
    GXSetScissor(0, 0, privateMembers.renderMode->fbWidth, privateMembers.renderMode->efbHeight);
    GXSetDispCopySrc(0, 0, (privateMembers.renderMode->fbWidth + 15) & 0xfff0, privateMembers.renderMode->efbHeight);
    GXSetDispCopyDst((privateMembers.renderMode->fbWidth + 15) & 0xfff0, privateMembers.renderMode->xfbHeight);
    GXSetDispCopyYScale(GXGetYScaleFactor(privateMembers.renderMode->efbHeight, privateMembers.renderMode->xfbHeight));
    GXSetCopyFilter(privateMembers.renderMode->aa, privateMembers.renderMode->sample_pattern,
                    1, privateMembers.renderMode->vfilter);

    if (privateMembers.renderMode->aa) {
        GXSetPixelFmt(GX_PF_RGB565_Z16, GX_ZC_LINEAR);
        privateMembers.depthFormat = privateMembers.depthBits = 16;
    } else {
        if (RenderContextExtensionBase::gEnableDestinationAlpha) {
            GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
            GXSetDither(privateMembers.ditherEnable ? 1 : 0);
        } else {
            GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
        }
        privateMembers.depthFormat = privateMembers.depthBits = 24;
    }
    GXCopyDisp(privateMembers.externalFrameBuffer, 1);
    VISetNextFrameBuffer(privateMembers.externalFrameBuffer);
    VIFlush();
    VIWaitForRetrace();
    VIWaitForRetrace();
    Private::gFrameBuffersInitialized = 1;
    return -1;
}
