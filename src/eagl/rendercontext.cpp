// EAGL's render context on the GameCube: the frame buffers, the end of a frame, GP break points, fog and copies of the
// embedded frame buffer. See docs/Rendering.md, docs/research/eagl-frame-setup.md and device-and-queue.md.
#include "EAGLGCBuffer.h"
#include "EAGLMaterial.h"
#include "EAGLProfiler.h"
#include "EAGLDeprecated.h"
#include "EAGLFrameCycles.h"
#include "SNDebugBreak.h"
#include <dolphin/mtx.h>
#include <dolphin/gx/GXBump.h>
#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXFifo.h>
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/gx/GXPerf.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/os/OSCache.h>
#include <dolphin/vi/vifuncs.h>

extern "C" void OSPanic(const char *, int, const char *, ...);
extern "C" void MEM_fill(void *, int, int);
extern "C" int OSDisableInterrupts();
extern "C" int OSRestoreInterrupts(int);
extern "C" SHAPE *SHAPE_create(int, int, int, int, int, int, int, int);

using namespace EAGL;
using namespace EAGLInternal;
typedef RenderContextPrivate Private;
typedef RenderContextExtension Extension;

// The write-gather pipe, seen through its float, double, word and byte ports.
union BlurPort {
    float value;
    unsigned int colour;
};
volatile BlurPort blurFifo __attribute__((address(0xcc008000)));
volatile double gatherPipeDouble __attribute__((address(0xcc008000)));
volatile unsigned char gatherPipeByte __attribute__((address(0xcc008000)));

static inline void BlurVertex(float x, float y, unsigned int colour, float u, float v) {
    blurFifo.value = x;
    blurFifo.value = y;
    blurFifo.value = 0.0f;
    blurFifo.colour = colour;
    blurFifo.value = u;
    blurFifo.value = v;
}

int RenderContextPrivate::gBeginEndNestLevel = 0;
volatile int RenderContextPrivate::gEndFrameProcessed = 1;
volatile unsigned short RenderContextPrivate::gCurrentToken = 0x8000;
unsigned short RenderContextPrivate::gBreakToken = 0;
int RenderContextPrivate::gBreakTokenCount = 1;
unsigned short RenderContextPrivate::gLastToken = 0;
int RenderContextPrivate::gDrawsDone = 0;
bool RenderContextPrivate::gUseVSyncCallback = false;
int RenderContextPrivate::gVSyncCallbackRefCount = 0;
volatile unsigned int RenderContextPrivate::gFrameCycles = 0xffffffff;
volatile unsigned int RenderContextPrivate::gLastCycleCount = 0;
GXRenderModeObj *RenderContextPrivate::gRenderMode = 0;
unsigned short RenderContextPrivate::gOverScanYAdjust = 0;
int RenderContextPrivate::gFrameBuffersInitialized = 0;
volatile int RenderContextPrivate::gWaitingForEndFrameToken = 0;
unsigned char RenderContextExtension::gDoScreenClear = 1;
bool RenderContextExtension::gIsDebugTokenEnabled = false;
void *RenderContextExtension::gVolatileBuffers[2] = {0, 0};
unsigned int RenderContextExtension::gVolatileBufferSize = 0x10000;
int RenderContextExtension::gCurrentVolatileBuffer = 0;
bool RenderContextExtension::gDataStuffing = false;
// The unknown words stand between the others in the original. Nothing refers to them, and their names are lost.
bool RenderContextExtensionBase::gEnableDestinationAlpha = false;
int RenderContextExtensionBase::gUnknown1 = 0;
float RenderContextExtensionBase::gOverrideMipmapLODBias = 0.0f;
FilterModeOverride RenderContextExtensionBase::gOverrideFilterMode = FMO_INHERIT;
AlphaWritesOverride RenderContextExtensionBase::gOverrideAlphaWrites = AWO_INHERIT;
int RenderContextExtensionBase::gUnknown2[2] = {0, 0};
MipMapModeOverride RenderContextExtensionBase::gOverrideMipMapMode = MMMO_INHERIT;
AnisotropyOverride RenderContextExtensionBase::gOverrideMaxAniso = (AnisotropyOverride)2;
volatile int RenderContextPrivate::gGPBreakPointHead = 0;
volatile int RenderContextPrivate::gGPBreakPointTail = 0;
bool RenderContextPrivate::GPBreak::gBreakSet = false;
int RenderContextExtensionBase::DEFAULT_BASE_VERBOSITY = 4;
int RenderContextExtension::DEFAULT_BASE_VERBOSITY = 3;
int RenderContextExtension::gUnknown3[6] = {0};
// The original keeps these five with the initialized data, though they have no value before startup.
VerbosityControl RenderContextExtensionBase::sVerbosityControl __attribute__((section(".data"))) = 4;
VerbosityControl RenderContextExtension::sVerbosityControl __attribute__((section(".data"))) = 3;
OSMessageQueue RenderContextPrivate::gMessageQueue __attribute__((section(".data")));
void *RenderContextPrivate::gMessages[1] __attribute__((section(".data")));
RenderContextPrivate::GPBreak RenderContextPrivate::gGPBreaklist[128] __attribute__((section(".data")));
volatile unsigned short RenderContextPrivate::gPixPassedZTest[4096];
volatile unsigned short RenderContextPrivate::gPixSubmitted[4096];
volatile unsigned char RenderContextPrivate::gVisibilityValid[4096];

RenderContextBase::RenderContextBase(RenderContextExtension *e, RenderContextPrivateBase *p)
    : extension(e), skipped(0), privateData(p) {}

RenderContextBase::~RenderContextBase() {
    while (privateData->firstViewPort)
        DeleteViewPort(privateData->firstViewPort);
}

RenderContext::RenderContext(Device *d)
    : RenderContextBase(&extensionData, &privateMembers), extensionData(this), privateMembers(this), device(d) {}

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

void RenderContext::BeginFrame() {
    RenderContextPrivate::gBeginEndNestLevel++;
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    Device::Get()->privateData.SetCurrentRenderContext(this);
    GeoPrimStateExtension::gCullClockwise = privateMembers.cullClockwise;
    GeoPrimStateExtension::gZWritesEnable = privateMembers.zWritesEnable;
    GeoPrimStateExtension::SetRenderContextStates();
    if (RenderContextExtensionBase::gEnableDestinationAlpha)
        GXSetDither(privateMembers.ditherEnable ? 1 : 0);
    ViewPortExtension::gpFirstViewPort = 0;
}

void RenderContextPrivate::DrawMotionBlurPoly() {
    unsigned int colour = (unsigned int)(motionBlurAmount * 224.0f);
    if (!colour)
        return;
    colour |= 0xffffff00;
    motionBlurTAR->Use();
    TevStage stage;
    stage.Use(0);
    TevStage::SetNumActiveStages(1);
    TevStage::SetHardware();
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GeoPrimStateExtension::SetCurrentVertex(0x5200, 1);
    GeoPrimStateExtension::SetAttributeFormat(5, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GeoPrimStateExtension::SetAttributeFormat(5, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GeoPrimStateExtension::SetAttributeFormat(5, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetCullMode(GX_CULL_NONE);
    Mtx44 projection;
    C_MTXOrtho(projection, 0.0f, height, 0.0f, width, 0.0f, -1.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetCurrentMtx(GX_IDENTITY);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_COPY);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_FALSE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXBegin(GX_QUADS, GX_VTXFMT5, 4);
    BlurVertex(0.0f, 0.0f, colour, 0.0f, 0.0f);
    BlurVertex(width, 0.0f, colour, 1.0f, 0.0f);
    BlurVertex(width, height, colour, 1.0f, 1.0f);
    BlurVertex(0.0f, height, colour, 0.0f, 1.0f);
    GXEnd();
    GeoPrimStateExtension::gStateInitialized = false;
}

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
    // Stand-in for a check that was compiled out. Its text is in the pool, right before this function's constant; the
    // condition is lost.
    if (0)
        PrintMessage(0, "ASSERT - external frame buffer address is out of bounds\n");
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

void RenderContextPrivate::ProcessEndFrame() {
    if (gEndFrameProcessed && gUseVSyncCallback)
        return;
    gDrawsDone = 0;
    ReleaseGPBreakPoint();
    if (blackFrameCount) {
        --blackFrameCount;
        if (!blackFrameCount) {
            VISetBlack(0);
            VIFlush();
        }
    }
    unsigned int now = FrameCycles();
    gFrameCycles = now - gLastCycleCount;
    gLastCycleCount = now;
    gEndFrameProcessed = 1;
    void *message;
    OSSendMessage(&gMessageQueue, &message, 0);
}

void RenderContextPrivate::VSyncCallback(unsigned long) {
    if (gDrawsDone)
        Device::Get()->GetCurrentRenderContext()->privateMembers.ProcessEndFrame();
}

void RenderContextPrivate::BreakPtCallback(unsigned int) {
    if (!gUseVSyncCallback) {
        gWaitingForEndFrameToken = 0;
        Device::Get()->GetCurrentRenderContext()->privateMembers.ProcessEndFrame();
    } else {
        gDrawsDone = 1;
    }
}

void RenderContextPrivate::ReceiveToken(unsigned short token) {
    if (token == 0x8000) {
        gWaitingForEndFrameToken = 0;
        return;
    }
    gLastToken = token;
    if ((token & 0xf000) == 0x4000) {
        unsigned int index = token & 0xfff;
        u32 topIn, topOut, bottomIn, bottomOut, clear, clocks;
        GXReadPixMetric(&topIn, &topOut, &bottomIn, &bottomOut, &clear, &clocks);
        gPixPassedZTest[index] = bottomOut + topOut;
        gPixSubmitted[index] = bottomIn + topIn;
        gVisibilityValid[index] = 1;
        ReleaseGPBreakPoint();
    }
}

void RenderContextExtension::SendDebugToken() {
    if (RenderContextPrivate::gCurrentToken == 0xdfff)
        RenderContextPrivate::gCurrentToken = 0x8000;
    ++RenderContextPrivate::gCurrentToken;
    GXSetDrawSync(RenderContextPrivate::gCurrentToken);
    if (RenderContextPrivate::gCurrentToken == RenderContextPrivate::gBreakToken && --RenderContextPrivate::gBreakTokenCount <= 0) {
        PrintMessage(0, "EAGL::RenderContextExtension::SendDebugToken -- Your token breakpoint has been reached.\n");
        SNDebugBreak();
    }
}

// Stand-in for a function that the linker dropped. Its names and texts are in the string pool; the arguments and the call are guessed.
void RenderContextExtension::SetPS2StyleOverBright(bool colours, bool alpha) {
    EAGL_DEPRECATED("RenderContextExtension::SetPS2StyleOverBright", "4.09.00", "TevStage::SetPS2StyleOverBright");
    TevStage::SetPS2StyleOverBright(colours, alpha);
}

void RenderContextExtension::GetPS2StyleOverBright() {
    EAGL_DEPRECATED("RenderContextExtension::GetPS2StyleOverBright", "4.09.00", "TevStage::GetPS2StyleOverBright");
}

void RenderContextExtension::StartDataStuffing(void *dest) {
    EAGL_DEPRECATED("RenderContextExtension::StartDataStuffing(void *dest)", "4.09.00",
                    "RenderContextExtension::StartDataStuffing(void *dest, unsigned int numbytes)");
}

void RenderContextPrivate::ProcessGPBreakPoint() {
    gGPBreaklist[gGPBreakPointTail].ProcessGPBreak();
}

void RenderContextPrivate::SetGPBreakPoint(unsigned int token, void (*callback)(unsigned int)) {
    gGPBreaklist[gGPBreakPointHead].SetGPBreak(token, callback);
    gGPBreakPointHead++;
    if (gGPBreakPointHead > 127)
        gGPBreakPointHead = 0;
}

void RenderContextPrivate::ReleaseGPBreakPoint() {
    int next = gGPBreakPointTail + 1;
    if (next > 127)
        next = 0;
    if (gGPBreaklist[gGPBreakPointTail].ReleaseGPBreak(gGPBreaklist[next]))
        gGPBreakPointTail = next;
}

void RenderContextPrivate::GPBreak::ProcessGPBreak() {
    callback(token);
}

bool RenderContextPrivate::GPBreak::ReleaseGPBreak(GPBreak &next) {
    if (!pointer)
        return false;
    void *nextPointer = (void *)next.pointer;
    if (nextPointer) {
        GXEnableBreakPt(nextPointer);
        gBreakSet = true;
    } else {
        GXDisableBreakPt();
        gBreakSet = (bool)nextPointer;
    }
    pointer = 0;
    return true;
}

void RenderContextPrivate::GPBreak::SetGPBreak(unsigned int t, void (*c)(unsigned int)) {
    void *readPointer, *writePointer;
    GXFlush();
    GXGetFifoPtrs(GXGetCPUFifo(), &readPointer, &writePointer);
    if (pointer) {
        while (pointer) {}
    }
    token = t;
    callback = c;
    int level = OSDisableInterrupts();
    pointer = (unsigned int)writePointer;
    if (!gBreakSet) {
        gBreakSet = true;
        GXEnableBreakPt(writePointer);
    }
    OSRestoreInterrupts(level);
}

void RenderContext::SetSize(float w, float h) {
    privateMembers.width = w;
    privateMembers.height = h;
}

void RenderContext::GetSize(float &w, float &h) const {
    w = privateMembers.width;
    h = privateMembers.height;
}

void RenderContext::SetZBufferDepth(int) {}

bool RenderContext::SetDepthBufferType(DepthBufferType) {
    return false;
}

void RenderContext::SetSyncToVBL(bool enable) {
    privateMembers.syncToVBL = enable;
    RenderContextPrivate::gUseVSyncCallback = enable;
}

bool RenderContext::SetZWritesEnable(bool enable) {
    privateMembers.zWritesEnable = enable;
    GeoPrimStateExtension::gZWritesEnable = enable;
    GeoPrimStateExtension::SetRenderContextStates();
    return true;
}

int RenderContext::SetupFrameBuffers() {
    unsigned short overscan = 0;
    if (!Private::gRenderMode) {
        switch (VIGetTvFormat()) {
        case 0:
            PrintMessage(0, "VI_NTSC\n");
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
            if (!((GCBuffer *)Extension::gVolatileBuffers[0])->Allocate(Extension::gVolatileBufferSize)) {
                PrintMessage(0, "RenderContext::SetupFrameBuffers() - Could not allocate a GCBuffer of size %d for volatile data\n", Extension::gVolatileBufferSize);
                OSPanic("rendercontext.cpp", 1275, "");
            }
            Extension::gVolatileBuffers[1] = new GCBuffer("Volatile buffer overflow.");
            if (!((GCBuffer *)Extension::gVolatileBuffers[1])->Allocate(Extension::gVolatileBufferSize)) {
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

void RenderContextExtension::SetFogParameters() {
    EAGL_DEPRECATED("RenderContextExtension::SetFogParameters", "4.09.00", "the new fog functions in RenderContextExtensionBase");
}

void RenderContextExtension::GetFogParameters() {
    EAGL_DEPRECATED("RenderContextExtension::GetFogParameters", "4.09.00", "the new fog functions in RenderContextExtensionBase");
}

void RenderContextExtensionBase::GetMaxAnisotropy() {
    EAGL_DEPRECATED("RenderContextExtensionBase::GetMaxAnisotropy", "4.09.00",
                    "RenderContextExtensionBase::GetMaxAnisotropyOverride");
}

void RenderContextExtension::WaitForDrawsToComplete() {
    GXDrawDone();
    RenderContext::gCurrentFrameNumber += 5;
}

void RenderContextExtension::SetVolatileBufferSize(unsigned int size) {
    if (!gVolatileBuffers[0])
        gVolatileBufferSize = size;
}

void *RenderContextExtension::GetCurrentVolatileBuffer() {
    return gVolatileBuffers[gCurrentVolatileBuffer];
}

void RenderContextExtension::StartDataStuffing(void *buffer, unsigned int size) {
    DCInvalidateRange(buffer, size);
    if (gDataStuffing)
        StopDataStuffing();
    gDataStuffing = true;
    GXRedirectWriteGatherPipe(buffer);
}

// Copies the buffer into the write-gather pipe, in 32-byte blocks, then doubles, then bytes.
void RenderContextExtension::StuffData(const void *data, unsigned int size) {
    const double *src = (const double *)data;
    while (size >= 32) {
        double a = src[0], b = src[1], c = src[2], d = src[3];
        size -= 32;
        src += 4;
        gatherPipeDouble = a;
        gatherPipeDouble = b;
        gatherPipeDouble = c;
        gatherPipeDouble = d;
    }
    while (size >= 8) {
        double a = *src;
        size -= 8;
        src++;
        gatherPipeDouble = a;
    }
    if (size) {
        const unsigned char *bytes = (const unsigned char *)src;
        do {
            gatherPipeByte = *bytes;
            bytes++;
        } while (--size);
    }
}

void RenderContextExtension::StopDataStuffing() {
    GXRestoreWriteGatherPipe();
    gDataStuffing = false;
}

// Stand-in for a function that the linker dropped. The constant for converting an unsigned number to a float stands here in
// the pool; that the number is the frame's cycles is a guess.
float RenderContextExtension::UnknownFrameCycles() {
    return RenderContextPrivate::gFrameCycles;
}

RenderContextPrivateBase::RenderContextPrivateBase(RenderContext *c)
    : next(0), context(c), currentViewPort(0), firstViewPort(0) {}

RenderContextPrivateBase::~RenderContextPrivateBase() {}

RenderContextPrivate::RenderContextPrivate(RenderContext *c)
    : RenderContextPrivateBase(c), renderMode(0), owner(c), width(640.0f), height(448.0f),
      depthBits(24), depthFormat(24), viX(-1), viY(-1), viXOrigin(-1), viYOrigin(-1),
      externalFrameBufferSize(0), externalFrameBuffer(0), fifoObject(0), fifoSize(0x40000), unknown_90(0), motionBlurTAR(0),
      motionBlurAmount(0.0f), motionBlurReady(0), motionBlurHalfSize(true),
      syncToVBL(true), cullClockwise(false), zWritesEnable(true), ditherEnable(true) {}

RenderContextPrivate::~RenderContextPrivate() {
    if (gVSyncCallbackRefCount) {
        gVSyncCallbackRefCount--;
        VISetPostRetraceCallback(0);
    }
    if (motionBlurTAR) {
        MEM_free((void *)motionBlurTAR->GetShape());
        delete motionBlurTAR;
    }
}

RenderContextExtensionBase::~RenderContextExtensionBase() {}

RenderContextExtensionBase::RenderContextExtensionBase(RenderContext *c) {
    fogEnable = false;
    fogStart = 0.0f;
    fogEnd = 0.0f;
    fogMode = (FogTableMode)0;
    fogColour.packed = 0;
    fogRangeAdjust = true;
    base = c;
}

RenderContextExtension::RenderContextExtension(RenderContext *c)
    : RenderContextExtensionBase(c), context(c), unknown_24(0) {}

RenderContextExtension::~RenderContextExtension() {}

void RenderContextExtensionBase::SetFogEnable(bool enable) {
    fogEnable = enable;
    EnactFogSettings();
}

void RenderContextExtensionBase::GetFogEnable(bool &enable) const {
    enable = fogEnable;
}

void RenderContextExtensionBase::SetFogTableMode(FogTableMode mode) {
    fogMode = mode;
    EnactFogSettings();
}

void RenderContextExtensionBase::SetFogStart(float start) {
    fogStart = start;
    EnactFogSettings();
}

void RenderContextExtensionBase::SetFogEnd(float end) {
    fogEnd = end;
    EnactFogSettings();
}

void RenderContextExtensionBase::SetFogColour(Colour colour) {
    fogColour = colour;
    EnactFogSettings();
}

void RenderContextExtensionBase::SetFogRangeAdjustEnable(bool enable) {
    fogRangeAdjust = enable;
    EnactFogSettings();
}

void RenderContextExtensionBase::EnactFogSettings() const {
    ViewPort *viewPort = base->GetCurrentViewPort();
    if (viewPort)
        viewPort->privateData.EnactFogSettings();
}

bool RenderContextExtensionBase::GetMipmapLODBiasOverride(float &bias) {
    bias = gOverrideMipmapLODBias;
    return true;
}

// Stand-in for a function that the linker dropped. The two limits stand here in the pool and are those of
// TAR::SetMIPMAPLODBias; the rest is guessed from that function and the getter.
bool RenderContextExtensionBase::SetMipmapLODBiasOverride(float bias) {
    if (bias > 3.99f)
        bias = 3.99f;
    else if (bias < -4.0f)
        bias = -4.0f;
    gOverrideMipmapLODBias = bias;
    return true;
}

bool RenderContextExtensionBase::GetFilterModeOverride(FilterModeOverride &mode) {
    mode = gOverrideFilterMode;
    return true;
}

bool RenderContextExtensionBase::GetAlphaWritesOverride(AlphaWritesOverride &mode) {
    mode = gOverrideAlphaWrites;
    return true;
}

bool RenderContextExtensionBase::GetMipMapModeOverride(MipMapModeOverride &mode) {
    mode = gOverrideMipMapMode;
    return true;
}

void RenderContextExtensionBase::GetMaxAnisotropyOverride(AnisotropyOverride &aniso) {
    aniso = gOverrideMaxAniso;
}

void RenderContextExtension::SetRenderMode(GXRenderModeObj &mode, unsigned short overScanY) {
    RenderContextPrivate::gRenderMode = &mode;
    RenderContextPrivate::gOverScanYAdjust = overScanY;
}

bool RenderContextExtension::GetDebugTokenEnable() {
    return gIsDebugTokenEnabled;
}

void RenderContextExtension::SetVISize(int x, int y) {
    context->privateMembers.viX = x;
    context->privateMembers.viY = y;
}

void RenderContextExtension::SetVideoOrigin(int x, int y) {
    if (x < -40)
        x = -40;
    else if (x > 40)
        x = 40;
    if (y < -16)
        y = -16;
    else if (y > 16)
        y = 16;
    if (context->privateMembers.renderMode) {
        context->privateMembers.renderMode->viXOrigin = x + 40;
        context->privateMembers.renderMode->viYOrigin = y + 16;
        VIConfigure(context->privateMembers.renderMode);
        VIFlush();
    } else {
        context->privateMembers.viXOrigin = (unsigned short)(x + 40);
        context->privateMembers.viYOrigin = (unsigned short)(y + 16);
    }
}

// Inferred: both places below make the picture the same way.
static inline SHAPE *CreateBlurShape(int width, int height) {
    SHAPE *shape = SHAPE_create(width, height, 16, 0, 0, 0, 0, 0);
    ((ShapeHeaderView *)shape)->flags |= 0x20000000;
    return shape;
}

void RenderContextExtension::EnableMotionBlur(float amount, bool halfSize) {
    RenderContextPrivate *p = &context->privateMembers;
    int w, h;
    if (halfSize) {
        w = (int)(p->width * 0.5f);
        h = (int)(p->height * 0.5f);
    } else {
        w = (int)p->width;
        h = (int)p->height;
    }
    if (!p->motionBlurTAR) {
        SHAPE *shape = CreateBlurShape(w, h);
        p->motionBlurTAR = new TAR(shape);
    } else if (halfSize != p->motionBlurHalfSize) {
        MEM_free((void *)p->motionBlurTAR->GetShape());
        SHAPE *shape = CreateBlurShape(w, h);
        p->motionBlurTAR->SwapShape(shape);
    }
    p->motionBlurHalfSize = halfSize;
    p->motionBlurAmount = amount;
}

// Stand-in for a function that the linker dropped. The nine numbers stand here in the pool; the first six have the shape of
// an indirect texture matrix. What it did with them is lost.
void RenderContextExtension::UnknownIndirectMatrix() {
    float matrix[2][3] = {{0.5f, 0.0f, 0.0f}, {0.0f, 0.5f, 0.0f}};
    float unknown[3] = {-10.0f, 0.0f, 1.0f};
    GXSetIndTexMtx(GX_ITM_0, matrix, (signed char)unknown[2]);
}

void RenderContextExtension::GetXFBInformation(void *&frameBuffer, GXRenderModeObj *&mode) const {
    frameBuffer = context->privateMembers.externalFrameBuffer;
    mode = context->privateMembers.renderMode;
}

void RenderContextExtension::SetScreenClearOptimization(bool enable) {
    gDoScreenClear = enable ? 1 : 0;
}

bool RenderContextExtension::GetScreenClearOptimization() {
    return gDoScreenClear == 1;
}

void RenderContextExtension::SetFifoSize(unsigned int size) {
    if (!RenderContextPrivate::gFrameBuffersInitialized)
        context->privateMembers.fifoSize = size;
}

void RenderContextExtension::SetEFBCopy(int left, int top, int width, int height, int dstWidth, int dstHeight,
                                        GXTexFmt format, unsigned char mipmap) {
    GXSetTexCopySrc(left, top, width, height);
    GXSetTexCopyDst(dstWidth, dstHeight, format, mipmap);
}

void RenderContextExtension::GetEFBAsTAR(TAR *tar, bool clear, bool sync, bool filter) {
    GXRenderModeObj *mode = context->privateMembers.renderMode;
    if (filter) {
        unsigned char softFilter[7] = {9, 9, 9, 10, 9, 9, 9};
        GXSetCopyFilter(mode->aa, mode->sample_pattern, GX_TRUE, softFilter);
    } else {
        GXSetCopyFilter(mode->aa, mode->sample_pattern, GX_FALSE, mode->vfilter);
    }
    GXCopyTex((void *)ShapePixels(tar->GetShape()), clear);
    GXSetCopyFilter(mode->aa, mode->sample_pattern, GX_TRUE, mode->vfilter);
    if (sync)
        GXPixModeSync();
}

// Stand-in for code that the linker dropped. The two names stand here in the pool; they read like the profiler's regions.
void RenderContextExtension::UnknownProfile() {
    PrintMessage(0, "End Frame");
    PrintMessage(0, "Wait for GP");
}
