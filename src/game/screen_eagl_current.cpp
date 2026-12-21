// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "LoopScreen.h"
#include "EAGLMaterial.h"
#include "Camera.h"
#include "Color.h"
#include "DrawContext.h"
#include "Fog.h"
#include "MohLoader.h"
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/vi.h>
#include <stdlib.h>
#include <stdio.h>

extern int g_beginEndNestLevel;
void MohGcVSyncCallback(unsigned long);
void DebugMsg(const char *, ...);
class CViewport {
  public:
    void SetRect(float, float, float, float);
    float left, top, right, bottom, width, height;
};

static inline EAGL::RenderContextExtension &CurrentExtension() {
    return EAGL::Device::Get()->GetCurrentRenderContext()->extensionData;
}

static inline void SetInitialFog(const CColor &c) {
    g_fog.colour = *(const unsigned int *)&c;
    EAGL::Colour packed;
    packed.packed = (c.r >> 1) << 24 | (c.g >> 1) << 16 | (c.b >> 1) << 8 | (c.a >> 1);
    CurrentExtension().SetFogColour(packed);
    g_fog.start = 80.0f;
    g_fog.SetW();
    CurrentExtension().SetFogStart(80.0f);
    g_fog.end = 100.0f;
    g_fog.SetW();
    CurrentExtension().SetFogEnd(100.0f);
    g_fog.mode = 1;
    CurrentExtension().SetFogEnable(true);
    CurrentExtension().SetFogTableMode((EAGL::FogTableMode)2);
    CurrentExtension().SetFogRangeAdjustEnable(false);
}

static inline void InvalidateProjection(CCamera &camera) {
    camera.cameraToClipValid = 0;
    camera.worldToClipValid = 0;
    camera.field_160 = 1;
}

CScreen *CScreenEAGL::SetCurrent() {
    int format = MohLoaderGc::InstanceGc()->tvFormat;
    if (format == 1) {
        width = 512;
        height = 528;
        m_sTickPerSecond = 50.0f;
        m_sTickValue = 1.1988f;
        m_sVideoMode = format;
    }
    SetupSafeArea();
    device = new EAGL::Device;
    if (!device->Init()) {
        DebugMsg("EAGL::Device initialization failed\n");
        exit(1);
    }
    context = device->NewRenderContext();
    context->SetSize(width, height);
    context->SetZBufferDepth(32);
    switch (VIGetTvFormat()) {
    case 0:
        context->extensionData.SetRenderMode(GXNtsc480IntDf, 16);
        context->extensionData.SetVISize(width, height);
        context->extensionData.SetVideoOrigin(0, 0);
        break;
    case 1:
    case 5: {
        // The original updates a local copy but passes the global mode.
        GXRenderModeObj pal = GXPal528IntDf;
        pal.fbWidth = width;
        context->extensionData.SetRenderMode(GXPal528IntDf, 0);
        context->extensionData.SetVISize(660, height);
        context->extensionData.SetVideoOrigin(-10, 0);
        break;
    }
    case 2:
        context->extensionData.SetRenderMode(GXMpal480IntDf, 16);
        context->extensionData.SetVISize(width, height);
        context->extensionData.SetVideoOrigin(0, 0);
        break;
    default:
        printf("ERROR! Unsupported video format.\n");
        for (;;) {}
    }
    context->extensionData.SetFifoSize(262144);
    EAGL::RenderContextExtension::SetVolatileBufferSize(32768);
    context->extensionData.EnableMotionBlur(0.0f, true);
    context->SetSyncToVBL(true);
    context->SetDepthBufferType((EAGL::DepthBufferType)1);
    context->SetupFrameBuffers();
    VISetPostRetraceCallback(MohGcVSyncCallback);

    float w, h;
    context->GetSize(w, h);
    CViewport &viewport = *(CViewport *)viewportStorage;
    viewport.SetRect(0, 0, w, h);
    CCamera &camera = *(CCamera *)cameraStorage;
    camera.nearClip = 0.0001f;
    InvalidateProjection(camera);
    camera.farClip = 10000.0f;
    InvalidateProjection(camera);
    camera.SetOrthographic(w * 0.5f, h * 0.5f);
    orthographic = NewDrawContext(camera, viewport);
    CColor grey(128, 128, 128, 128);
    SetInitialFog(grey);

    // Two initial clears, then a further frame transition before handing off.
    context->BeginFrame();
    ++g_beginEndNestLevel;
    SetClear(true);
    orthographic->Begin(1);
    orthographic->End();
    context->EndFrame();
    --g_beginEndNestLevel;
    context->BeginFrame();
    ++g_beginEndNestLevel;
    orthographic->Begin(1);
    orthographic->End();
    context->EndFrame();
    --g_beginEndNestLevel;
    context->BeginFrame();
    ++g_beginEndNestLevel;
    context->EndFrame();
    --g_beginEndNestLevel;
    context->BeginFrame();
    ++g_beginEndNestLevel;
    return CScreen::SetCurrent();
}
