#ifndef GAME_EAGL_RENDER_CONTEXT_H
#define GAME_EAGL_RENDER_CONTEXT_H
// AI-assisted runtime views of EAGL's render context; see docs/Rendering.md. Class, method and
// static-member names come from the symbol table. Instance member names are inferred from use and
// only the offsets the reconstructed code touches are established.
#include "EAGLGeoPrimState.h"
#include "EAGLMemory.h"
#include "TARExtension.h"
#include "EAGLRenderContextPrivateBase.h"
#include "EAGLRenderContextExtensionBase.h"
#include "EAGLViewPort.h"
#include <dolphin/gx/GXStruct.h>
#include <dolphin/gx/GXFifo.h>
#include <dolphin/os/OSMessage.h>
namespace EAGL {
// Enumerator values are not established by the code that receives them.
enum DepthBufferType {};
class Device;
}
namespace EAGLInternal {
class DevicePrivate {
  public:
    unsigned int unknown00[2];
    EAGL::RenderContextBase *contexts; // Device +0x0c
    int initialized;                  // Device +0x10
    DevicePrivate();
    ~DevicePrivate();
    static EAGL::Device *gpCurrentDevice;
    static EAGL::RenderContext *gpCurrentRenderContext, *gpCurrentTextureRenderContext;
    static EAGL::RenderContextBase *gpCurrentContext;
    static void *gpUnknown; // Zero and never used.
    void SetCurrentRenderContext(EAGL::RenderContext *);
};

class RenderContextPrivate : public RenderContextPrivateBase {
  public:
    // Offsets below are relative to this object, which sits at +56 in EAGL::RenderContext.
    GXRenderModeObj *renderMode; // +20
    EAGL::RenderContext *owner;  // +24
    float width, height;         // +28, +32
    int depthBits, depthFormat;  // +36, +40: inferred, both default to 24.
    int viX, viY;                // +44, +48: default -1.
    int viXOrigin, viYOrigin;    // +52, +56: default -1.
    unsigned int externalFrameBufferSize; // +60
    GXRenderModeObj adjustedMode; // +64
    void *fifo;                  // +124
    void *externalFrameBuffer;   // +128
    volatile int blackFrameCount; // +132: inferred, counts down to VISetBlack(0).
    GXFifoObj *fifoObject;       // +136
    unsigned int fifoSize;       // +140
    unsigned int unknown_90;     // +144
    EAGL::TAR *motionBlurTAR;    // +148
    float motionBlurAmount;      // +152
    unsigned int motionBlurReady;// +156
    bool motionBlurHalfSize;     // +160
    bool syncToVBL;              // +164
    bool cullClockwise;          // +168
    bool zWritesEnable;          // +172
    bool ditherEnable;           // +176
    RenderContextPrivate(EAGL::RenderContext *);
    virtual ~RenderContextPrivate();
    struct GPBreak {
        unsigned int pointer;
        unsigned int token;
        void (*callback)(unsigned int);
        void ProcessGPBreak();
        bool ReleaseGPBreak(GPBreak &);
        void SetGPBreak(unsigned int, void (*)(unsigned int));
        static bool gBreakSet;
    };
    static int gBeginEndNestLevel;
    static volatile int gEndFrameProcessed;
    static volatile unsigned short gCurrentToken;
    static unsigned short gBreakToken;
    static int gBreakTokenCount;
    static unsigned short gLastToken;
    static int gDrawsDone;
    void ProcessEndFrame();
    static bool gUseVSyncCallback;
    static int gVSyncCallbackRefCount;
    static volatile unsigned int gFrameCycles;
    static volatile unsigned int gLastCycleCount;
    static GXRenderModeObj *gRenderMode;
    static unsigned short gOverScanYAdjust;
    static int gFrameBuffersInitialized;
    static volatile int gWaitingForEndFrameToken;
    static volatile int gGPBreakPointHead;
    static volatile int gGPBreakPointTail;
    static OSMessageQueue gMessageQueue;
    static void *gMessages[1];
    static GPBreak gGPBreaklist[128];
    void DrawMotionBlurPoly();
    static void VSyncCallback(unsigned long);
    static void BreakPtCallback(unsigned int);
    static void ReceiveToken(unsigned short);
    static void ProcessGPBreakPoint();
    static void SetGPBreakPoint(unsigned int, void (*)(unsigned int));
    static void ReleaseGPBreakPoint();
    static volatile unsigned short gPixPassedZTest[4096];
    static volatile unsigned short gPixSubmitted[4096];
    static volatile unsigned char gVisibilityValid[4096];
};
}
extern "C" int MEM_free(void *);
namespace EAGL {
class RenderContextExtension : public RenderContextExtensionBase {
  public:
    RenderContext *context; // +32
    int unknown_24;         // +36
    RenderContextExtension(RenderContext *);
    virtual ~RenderContextExtension();
    static void WaitForDrawsToComplete();
    static void SetVolatileBufferSize(unsigned int);
    static void *GetCurrentVolatileBuffer();
    static void StartDataStuffing(void *, unsigned int);
    // Old functions that the linker dropped. Only their names are known.
    static void StartDataStuffing(void *);
    static void SetPS2StyleOverBright(bool, bool);
    static void GetPS2StyleOverBright();
    void SetFogParameters();
    void GetFogParameters();
    // Stand-ins: the constants of dropped functions whose names are unknown.
    static float UnknownFrameCycles();
    static void UnknownIndirectMatrix();
    static void UnknownProfile();
    static void StuffData(const void *, unsigned int);
    static void StopDataStuffing();
    void EnableMotionBlur(float, bool);
    void SetRenderMode(GXRenderModeObj &, unsigned short);
    static void SendDebugToken();
    static bool GetDebugTokenEnable();
    void SetVISize(int, int);
    void SetVideoOrigin(int, int);
    void GetXFBInformation(void *&, GXRenderModeObj *&) const;
    static void SetScreenClearOptimization(bool);
    static bool GetScreenClearOptimization();
    void SetFifoSize(unsigned int);
    void SetEFBCopy(int, int, int, int, int, int, GXTexFmt, unsigned char);
    void GetEFBAsTAR(TAR *, bool, bool, bool);
    static int DEFAULT_BASE_VERBOSITY; // Inferred: the level 3 stands in the data, but its name is lost.
    static VerbosityControl sVerbosityControl;
    static unsigned char gDoScreenClear;
    static bool gIsDebugTokenEnabled;
    static void *gVolatileBuffers[2];
    static unsigned int gVolatileBufferSize;
    static int gCurrentVolatileBuffer;
    static bool gDataStuffing;
    static int gUnknown3[6]; // Zero and never used.
};
}
#include "EAGLRenderContextBase.h"
namespace EAGL {
class RenderContext : public RenderContextBase {
  public:
    RenderContextExtension extensionData;       // +16
    EAGLInternal::RenderContextPrivate privateMembers; // +56
    Device *device;                             // +236
    RenderContext(Device *);
    virtual ~RenderContext();
    static void *operator new(unsigned int n) { return EAGLInternal::EAGLMalloc(n, 0); }
    static void operator delete(void *p, unsigned int n) { EAGLInternal::EAGLFree(p, n); }
    virtual void BeginFrame();
    virtual void EndFrame();
    virtual void GetSize(float &, float &) const;
    void SetSize(float, float);
    void SetZBufferDepth(int);
    int SetupFrameBuffers();
    bool SetDepthBufferType(DepthBufferType);
    void SetSyncToVBL(bool);
    bool SetZWritesEnable(bool);
    static int gCurrentFrameNumber;
    static VerbosityControl sVerbosityControl;
};
}
#endif
