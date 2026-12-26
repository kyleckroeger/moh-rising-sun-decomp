// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#pragma implementation "Screen.h"
#pragma implementation "LoopScreen.h"
#include "profile.h"
#include <map>
#include "CRC.h"
#include "LoopScreen.h"
#include "Fader.h"
#include "Color.h"
#include "EAGLMaterial.h"
#include "DrawContextEAGL.h"
#include "EAGLDynamicLoader.h"
#include "DwiNew.h"
#include "Fog.h"
#include "MohLoader.h"
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/vi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" void *DWI_alloc(const char *, int, int);
extern "C" int DWI_free(void *);
extern const char *g_memLabel;
// Inline in the original, where some header held it, but a function with "..." is never expanded. The linker kept this
// file's copy. The release build drops the message.
inline void DebugMsg(const char *, ...) {}

static CScreen *g_prevScreen = 0;
static unsigned int g_WaitFrameNum = 0;
static volatile int g_bSwap = 0; // The retrace path can change it.
// Six words that no surviving function uses. Their names and use are unknown; Frontline's fifo has 0x40000 bytes.
static int unknown_802c1b64 = 0;
static int unknown_802c1b68 = 0;
static int unknown_802c1b6c = 0;
static int unknown_802c1b70 = 0;
static int unknown_802c1b74 = 0x40000;
static int unknown_802c1b78 = 0xc000;

CScreen *CScreen::m_spScreen = 0;
volatile int CScreen::m_sFrameNum = 0;
float CScreen::m_sTickValue = 1.0f;
float CScreen::m_sTickPerSecond = 59.94f;
int CScreen::m_sVideoMode = 0;
float CScreen::m_2dXScale = 1.0f;
float CScreen::m_2dYScale = 1.0f;
float CScreen::m_2dXDisp = 0.0f;
float CScreen::m_2dYDisp = 0.0f;
int g_beginEndNestLevel = 0;
static int unknown_802c1ba4 = 0; // Also unused.
inline CFog::CFog() { unknown40 = 0; }
CFog g_fog;

// Stand-in: only functions that the linker removed used the seven words above. Their names, number and purpose are
// unknown; this one keeps the compiler from dropping the words.
static int RemovedFunction() {
    return unknown_802c1b64 + unknown_802c1b68 + unknown_802c1b6c + unknown_802c1b70 + unknown_802c1b74 +
           unknown_802c1b78 + unknown_802c1ba4;
}

struct SafeArea {
    int top, left, right, bottom;
};
void CScreen::SetupSafeArea() {
    SafeArea area;
    const float fx = 0.03515625f;
    const float fy = 0.07499999f;
    float dx = fx;
    float dy = fy;
    dx *= (int)width;
    dy *= height;

    area.top = dy;
    area.left = dx;
    area.right = width - dx;
    area.bottom = height - dy;
    m_2dXScale = (float)(area.right - area.left) / width;
    m_2dYScale = (float)(area.bottom - area.top) / height;
    m_2dXDisp = area.right - width * m_2dXScale;
    m_2dYDisp = area.bottom - height * m_2dYScale;
}

CScreen::CScreen(EScreenWidth w, int h, EFrameFormat frame, EDepthFormat depth)
    : clear(true), field08(0), width(w), height(h), frameFormat(frame), depthFormat(depth),
      viewToScreenValid(0) {}

CScreen::~CScreen() {
    if (m_spScreen == this)
        m_spScreen = g_prevScreen;
    else if (g_prevScreen == this)
        g_prevScreen = 0;
}

void CScreen::Init() {}

CScreen *CScreen::SetCurrent() {
    unsigned int w = width;
    int h = height;
    m_sWidth = w;
    m_sHeight = h;
    m_sWidthScale = w * (1.0f / 640.0f);
    m_sHeightScale = h * (1.0f / 448.0f);
    CScreen *previous = m_spScreen;
    if (previous != this) {
        g_prevScreen = previous;
        m_spScreen = this;
    }
    return previous;
}

int CScreen::Flip() {
    g_bSwap = 1;
    return 0;
}

int CScreen::Wait() {
    while (g_bSwap == 1) {}
    unsigned int elapsed = m_sFrameNum - g_WaitFrameNum;
    g_WaitFrameNum = m_sFrameNum;
    CFader::Update((float)elapsed);
    return elapsed;
}

void CScreen::ResetTimer() {
    unsigned int &previous = g_WaitFrameNum;
    previous = VIGetRetraceCount();
    m_sFrameNum = previous + 1;
}

// CScreen::GetVSyncs records and returns the retrace count.
int CScreen::GetVSyncs() {
    m_sFrameNum = VIGetRetraceCount();
    return m_sFrameNum;
}

void CScreen::SetClear(bool value) { clear = value; }

void CScreenEAGL::SetClear(bool value) {
    CScreen::SetClear(value);
    EAGL::RenderContextExtension::SetScreenClearOptimization(clear);
}

// CScreen's clear state and the depth buffer's largest value.
void CScreen::SetClearColor(const CColor &color) { clearColor = color; }

int CScreen::GetDepthBufferMax() const {
    switch (depthFormat) {
    case 0:
        return 0x7fff;
    case 1:
        return 0x7fffff;
    case 2:
        return 0x7fffffff;
    }
    return 0;
}

bool CScreen::GetClear() const { return clear; }

const CColor &CScreen::GetClearColor() const { return clearColor; }

void CScreen::Clear() {}

// Adapted from kyleckroeger and contributors' CC0 Frontline Screen.cpp.
static inline void ScaleScreen(CMatrix &matrix, const CVector3 &scale) {
    matrix.row[0].x *= scale.x;
    matrix.row[0].y *= scale.y;
    matrix.row[0].z *= scale.z;
    matrix.row[1].x *= scale.x;
    matrix.row[1].y *= scale.y;
    matrix.row[1].z *= scale.z;
    matrix.row[2].x *= scale.x;
    matrix.row[2].y *= scale.y;
    matrix.row[2].z *= scale.z;
    matrix.row[3].x *= scale.x;
    matrix.row[3].y *= scale.y;
    matrix.row[3].z *= scale.z;
}
const CMatrix &CScreen::GetTMViewToScreen() const {
    if (!viewToScreenValid) {
        float depth = -0.03125f * (unsigned int)GetDepthBufferMax();
        CVector3 scale((int)width / 2, -height / 2, depth);
        viewToScreen.BuildTrans(CVector3(0.0f, 0.0f, -1.0f));
        ScaleScreen(viewToScreen, scale);
        viewToScreen.row[3].x = 2048.0f;
        viewToScreen.row[3].y = 2048.0f;
        viewToScreenValid = 1;
    }
    return viewToScreen;
}

int CScreen::CaptureCB() {
    DebugMsg("CScreen::CaptureCB() does nothing...\n");
    return 0;
}

CScreenEAGL::CScreenEAGL(EScreenWidth w, EFrameFormat frame, EDepthFormat depth)
    : CScreen(w, 448, frame, depth), device(0), context(0), loader(0), viewport(0, 0, w, 448) {
    orthographic = 0;
    field3b4 = 0;
    field3b8 = 0;
}

CScreenEAGL::~CScreenEAGL() {
    Shutdown();
}

static inline const int &MaxFrames(const int &a, const int &b) { return a < b ? b : a; }
int CScreenEAGL::Wait() {
    if (g_bSwap) {
        m_sFrameNum = VIGetRetraceCount();
        context->EndFrame();
        --g_beginEndNestLevel;
        context->BeginFrame();
        ++g_beginEndNestLevel;
    }
    int elapsed = m_sFrameNum - g_WaitFrameNum;
    g_WaitFrameNum = m_sFrameNum;
    return MaxFrames(elapsed, 1);
}

static int EAGL_mem_class = 1024;

static void *EAGL_new(unsigned int size, const char *name) {
    char label[256];
    if (g_memLabel && !strcmp(g_memLabel, "Effects") && name && !strcmp(name, "EAGL::TAR new"))
        printf("Possible leak");
    if (g_memLabel && !strcmp(g_memLabel, "Player") && name && !strcmp(name, "EAGL::TAR new"))
        printf("Possible leak");
    if (g_memLabel && *g_memLabel && name && *name)
        sprintf(label, "(%s) %s", g_memLabel, name);
    else if (g_memLabel && *g_memLabel)
        sprintf(label, "(%s)EAGL", g_memLabel);
    else if (name && *name)
        sprintf(label, "(top level) %s", name);
    else
        sprintf(label, "(top level) unknown EAGL");
    return DWI_alloc(label, size, EAGL_mem_class);
}

static void EAGL_delete(void *p, unsigned int) { DWI_free(p); }

void CScreenEAGL::MemInit() {
    EAGL::Device::SetNewOverride(EAGL_new);
    EAGL::Device::SetDeleteOverride(EAGL_delete);
}

void MohGcVSyncCallback(unsigned long) {
    static int framecount = 0;
    ++framecount;
    EAGL::Device::Get()->GetCurrentRenderContext();
    if (EAGLInternal::RenderContextPrivate::gDrawsDone && framecount > 1) {
        EAGL::Device::Get()->GetCurrentRenderContext()->privateMembers.ProcessEndFrame();
        framecount = 0;
    }
}

static inline EAGL::RenderContextExtension &CurrentExtension() {
    return EAGL::Device::Get()->GetCurrentRenderContext()->extensionData;
}
static inline void SetInitialFog(CFog &fog, const CColor &c) {
    fog.colour = c;
    EAGL::Colour packed;
    packed.packed = (c.r >> 1) << 24 | (c.g >> 1) << 16 | (c.b >> 1) << 8 | (c.a >> 1);
    CurrentExtension().SetFogColour(packed);
    fog.start = 80.0f;
    fog.SetW();
    CurrentExtension().SetFogStart(80.0f);
    fog.end = 100.0f;
    fog.SetW();
    CurrentExtension().SetFogEnd(100.0f);
    fog.mode = 1;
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
    device = new ("source/Screen.cpp:1075") EAGL::Device;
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
    viewport.SetRect(0, 0, w, h);
    CCamera &camera = this->camera;
    camera.nearClip = 0.0001f;
    InvalidateProjection(camera);
    camera.farClip = 10000.0f;
    InvalidateProjection(camera);
    camera.SetOrthographic(w * 0.5f, h * 0.5f);
    orthographic = NewDrawContext(camera, viewport);
    CColor grey(128, 128, 128, 128);
    SetInitialFog(g_fog, grey);

    // Two initial clears, then a further frame transition before handing off.
    context->BeginFrame();
    ++g_beginEndNestLevel;
    SetClear(true);
    orthographic->BeginDraw(true);
    orthographic->EndDraw();
    context->EndFrame();
    --g_beginEndNestLevel;
    context->BeginFrame();
    ++g_beginEndNestLevel;
    orthographic->BeginDraw(true);
    orthographic->EndDraw();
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

void CScreenEAGL::Shutdown() {
    if (orthographic) {
        delete orthographic;
        orthographic = 0;
    }
    if (context) {
        device->DeleteRenderContext(context);
        context = 0;
    }
    if (loader) {
        delete loader;
        loader = 0;
    }
    if (device) {
        delete device;
        device = 0;
    }
}

CDrawContext *CScreenEAGL::GetOrthographicDrawContext() const {
    return orthographic;
}

CDrawContext *CScreenEAGL::NewDrawContext(const CCamera &camera, const CViewport &viewport) const {
    EAGL::ViewPort *view = context->NewViewPort();
    if (view) {
        EAGL::Colour black;
        black.packed = 0xff;
        float width = viewport.width;
        float height = viewport.height;
        float left = viewport.left;
        float top = viewport.top;
        view->SetBackgroundColour(black);
        view->SetGuardBandScale(2.0f);
        view->SetEnableModelSphereCull(0);
        view->SetShape(left, top, width, height, 0.0f, 1.0f);
        CDrawContext *draw = ::new ("source/Screen.cpp:1413")
            CDrawContextEAGL(camera, viewport, *this, view, (unsigned int)GetDepthBufferMax());
        if (!draw)
            context->DeleteViewPort(view);
        return draw;
    }
    return 0;
}

void CScreenEAGL::DeleteDrawContext(CDrawContext *draw) const {
    CDrawContextEAGL *eagl = (CDrawContextEAGL *)draw;
    if (eagl->viewPort) {
        context->DeleteViewPort(eagl->viewPort);
        eagl->viewPort = 0;
    }
    delete draw;
}

// Also inline in the original, and never expanded: the linker kept this file's copy. The calls above must come first.
inline void CFog::SetW() {}
