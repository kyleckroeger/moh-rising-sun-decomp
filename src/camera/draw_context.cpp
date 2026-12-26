// AI-assisted reconstruction from GR8E69: the global colour modifier, the draw context's matrices, fog and queued draws, and
// its EAGL version. See docs/Rendering.md.
#include "profile.h"
#include <vector>
#include "CRC.h"
#include "DrawCommandQueue.h"
#include "Camera.h"
#include "Color.h"
#include "DrawContextEAGL.h"
#include "EAGLDynamicLoader.h"
#include "Fog.h"
#include "LoopScreen.h"
#include "MatrixProduct.h"
#include "NormColor.h"
#include "Viewport.h"

extern "C" int ScreenshotIsActive();
extern "C" void GetScreenshotViewportOffsets(float *, float *);
extern "C" void GXGetViewportv(float *);
extern "C" void GXSetViewport(float, float, float, float, float, float);

namespace GlobalColorModifier {
static CNormColor defaultScale(1.0f, 1.0f, 1.0f, 1.0f);
static CNormColor defaultOffset(0.0f, 0.0f, 0.0f, 0.0f);
CNormColor scale;
CNormColor offset;

void Init() {
    SetDefaults();
    EAGL::DynamicLoader::RegisterVar("GlobalColorScale", &scale);
    EAGL::DynamicLoader::RegisterVar("GlobalColorOffset", &offset);
}

void SetScale(const CNormColor &color) { scale = color; }

void SetOffset(const CNormColor &color) {
    offset.r = color.r;
    offset.g = color.g;
    offset.b = color.b;
    offset.a = color.a;
}

void SetScale(const CColor &color) {
    scale.r = color.r;
    scale.g = color.g;
    scale.b = color.b;
    scale.a = color.a;
    const float toUnit = 0.00392156886f;
    scale.r *= toUnit;
    scale.g *= toUnit;
    scale.b *= toUnit;
    scale.a *= toUnit;
}

// Stand-in, named for its twin: here .rodata holds SetScale's two constants once more, and no surviving function reads
// them.
void SetOffset(const CColor &color) {
    offset.r = color.r;
    offset.g = color.g;
    offset.b = color.b;
    offset.a = color.a;
    const float toUnit = 0.00392156886f;
    offset.r *= toUnit;
    offset.g *= toUnit;
    offset.b *= toUnit;
    offset.a *= toUnit;
}

void SetDefaults() {
    SetScale(defaultScale);
    SetOffset(defaultOffset);
}
} // namespace GlobalColorModifier

int CDrawContext::b_ReverseParticleVsTranslucentSorting = 0;

CDrawContext::CDrawContext(const CCamera &cam, const CViewport &vp, const CScreen &scr)
    : modelView(0), worldToCamera(&cam.worldToCamera), cameraToClip(&cam.cameraToClip),
      clipToView(&vp.GetTMClipToView()), viewToScreen(&scr.GetTMViewToScreen()),
      camera(const_cast<CCamera *>(&cam)), fog(0), scale(1.0f, 1.0f, 1.0f),
      viewport(const_cast<CViewport *>(&vp)), appliedViewport(0), screen(&scr),
      lights(0), projectors(0), drawArgument(0) {
    MultiplyRows(worldToClip.row, *worldToCamera, *cameraToClip);
    MultiplyRows(clipToScreen.row, *clipToView, *viewToScreen);
    MultiplyRows(worldToScreen.row, worldToClip, clipToScreen);
}

void CDrawContext::SetCamera(CCamera &next) {
    camera = &next;
    worldToCamera = &next.worldToCamera;
    cameraToClip = &next.cameraToClip;
    MultiplyRows(worldToClip.row, *worldToCamera, *cameraToClip);
}

void CDrawContext::SetViewport(CViewport &next) {
    viewport = &next;
    clipToView = &next.GetTMClipToView();
    MultiplyRows(clipToScreen.row, *clipToView, *viewToScreen);
    MultiplyRows(worldToScreen.row, worldToClip, clipToScreen);
}

// Stand-in: a 0.0f and a 1.0f before GetFogValue's belong to a function that the linker removed. A clamp is a guess.
static float RemovedFunction1(float value) {
    if (value < 0.0f)
        return 0.0f;
    return value > 1.0f ? 1.0f : value;
}

bool CDrawContext::GetFogValue(float distance, float &value) {
    value = 0.0f;
    float start = fog->start;
    float end = fog->end;
    if (fog->mode == 1)
        value = (distance - start) / (end - start);
    float bound = 0.0f;
    if (!(value >= bound))
        value = bound;
    bound = 1.0f;
    if (!(value <= bound))
        value = bound;
    bound = 0.0f;
    return value > bound;
}

// Stand-in: 1, 0 and 0.5 with the constant of a signed conversion lie between GetFogValue's and BeginDraw's. One removed
// function or more; scaling by a size in pixels is a guess.
static float RemovedFunction2(float value, int size) {
    if (value > 1.0f)
        return 0.0f;
    return value * 0.5f * size;
}

void CDrawContext::InitCommands() {
    for (int i = 0; i <= 12; i++) {
        while (bins[i].size())
            bins[i].pop();
    }
}

void CDrawContext::AddCommand(ERenderBins bin, const DrawCommand &command) {
    DrawCommandData data;
    data.command = command;
    if (modelView)
        data.transform = *modelView;
    else
        data.transform.Ident();
    bins[bin].push(data);
}

void CDrawContext::ExecCommands() {
    CMatrix *previous = modelView;
    for (int i = 0; i <= 12; i++) {
        int bin = i;
        if (b_ReverseParticleVsTranslucentSorting) {
            if (i == 8)
                bin = 9;
            else if (i == 9)
                bin = 8;
        }
        while (!bins[bin].empty()) {
            const DrawCommandData &next = bins[bin].top();
            modelView = const_cast<CMatrix *>(&next.transform);
            next.command.execute(*this, const_cast<void **>(next.command.parameters));
            bins[bin].pop();
        }
    }
    modelView = previous;
}

CDrawContextEAGL::CDrawContextEAGL(const CCamera &camera, const CViewport &viewport, const CScreen &screen,
                                   EAGL::ViewPort *viewPort, float value)
    : CDrawContext(camera, viewport, screen) {
    unknown230 = value;
    this->viewPort = viewPort;
}

CDrawContextEAGL::~CDrawContextEAGL() {
    viewPort = 0;
}

void CDrawContextEAGL::BeginDraw(bool clear) {
    CMatrix viewMatrix;
    CMatrix *view = &viewMatrix;
    const CMatrix &worldToCamera = camera->worldToCamera;
    view->BuildScale(CVector3(1.0f, 1.0f, -1.0f));
    CMatrix::s_TempMat = *view;
    view->Multiply(worldToCamera, CMatrix::s_TempMat);
    viewPort->SetViewMatrix(*(const MATRIX4 *)view);
    if (viewport->dirty || ScreenshotIsActive() || appliedViewport != viewport) {
        appliedViewport = viewport;
        float top = viewport->top;
        float left = viewport->left;
        float height = viewport->bottom - top;
        float width = viewport->right - left;
        viewPort->SetShape(left, top, width, height, 0.0f, 1.0f);
        viewport->dirty = 0;
    }
    if (camera->field_160) {
        if (camera->perspective) {
            EAGL::ViewPort *port = viewPort;
            float fov = camera->GetHFOV() * 57.295776f;
            float aspect = camera->GetHFOV() / camera->GetVFOV();
            port->SetPerspective(fov, aspect, camera->nearClip, camera->farClip);
        } else {
            viewPort->SetOrthographicScreenSpace(camera->nearClip, camera->farClip);
        }
        camera->field_160 = 0;
    }
    viewPort->BeginView();
    if (ScreenshotIsActive()) {
        float x, y;
        GetScreenshotViewportOffsets(&x, &y);
        float vp[6];
        GXGetViewportv(vp);
        vp[0] += x;
        vp[1] += y;
        GXSetViewport(vp[0], vp[1], vp[2], vp[3], vp[4], vp[5]);
    }
    if (clear) {
        int flags = 2;
        g_screen.context->SetZWritesEnable(true);
        if (screen->GetClear())
            flags = 3;
        viewPort->ClearViewPort((EAGL::ClearFlags)flags);
    }
}

void CDrawContextEAGL::EndDraw() {
    viewPort->EndView();
}

// The original read these two here: their strings lie between BeginDraw's constants and InitClass's.
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"

// Packed RGBA. The original sets both at startup, so their type has a constructor.
struct VertexColour {
    unsigned int packed;
    VertexColour(unsigned int value) : packed(value) {}
};
static VertexColour sVertColors[2] = {~0u, ~0u};
static unsigned char sParamBlock[16] __attribute__((aligned(16))) = {0};
static float sVertices[8] = {0};
static int initialized = 0;
static GeoPrim_SingleDrawGouraud sGeoPrim;
static EAGL::GeoPrimState sGeoPrimState;
static EAGL::DrawArray sDrawArray;

void CDrawContextEAGL::InitClass() {
    if (!initialized) {
        sGeoPrimState.SetPrimitiveType((EAGL::PrimitiveType)-4);
        sGeoPrimState.SetShading(EAGL::S_GOURAUD);
        sGeoPrimState.SetTextureEnable(false);
        sGeoPrimState.SetAlphaTestEnable(false);
        sGeoPrimState.SetTransparencyMethod((EAGL::TransparencyMethod)0);
        sGeoPrimState.SetAlphaBlendMode((EAGL::AlphaBlendMode)0);
        sGeoPrimState.SetDepthTestMethod((EAGL::DepthTestMethod)6);
        sDrawArray.SetGeoPrim(&sGeoPrim);
        sDrawArray.SetPrimitiveType((EAGL::PrimitiveType)-4);
        sDrawArray.SetParamName("Parameters");
        sDrawArray.SetVar("Coordinates", sVertices, 16, -1);
        sDrawArray.SetVar("Colours", sVertColors, 4, -1);
        sDrawArray.SetVar("Parameters", sParamBlock, 0, -1);
        sDrawArray.SetVar("MVMatrix", EAGL::ViewPort::gpModelViewProjectionMatrix, 0, -1);
        initialized = 1;
    }
}

static inline void Rebuild(EAGL::GeoPrimState &state) {
    state.~GeoPrimState();
    new (&state) EAGL::GeoPrimState;
}

static inline void Rebuild(EAGL::DrawArray &array) {
    array.~DrawArray();
    new (&array) EAGL::DrawArray;
}

void CDrawContextEAGL::ShutdownClass() {
    new (&sGeoPrim) GeoPrim_SingleDrawGouraud;
    Rebuild(sGeoPrimState);
    Rebuild(sDrawArray);
    initialized = 0;
}

void CDrawContextEAGL::ClearZBuffer() {
    viewPort->ClearViewPort((EAGL::ClearFlags)2);
}

bool CDrawContextEAGL::IsSphereInView(const CVector3 &center, float radius) {
    return viewPort->IsSphereInView(*(const COORD3 *)&center, radius);
}
