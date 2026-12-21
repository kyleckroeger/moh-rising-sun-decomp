// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "SpriteDraw.h"
#include "OffsetPtr.h"

void CSprite::InitClass(CScreen *screen) {
    g_pScreen = screen;
    pEaglDrawTex = new (EAGLInternal::EAGLMalloc(sizeof(EAGL::DrawTextured), 0)) EAGL::DrawTextured;
    pEaglDrawTex->Init();
    EAGL::GeoPrimState *state = pEaglDrawTex->GetState();
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->SetAlphaBlendMode(EAGL::ABM_BLEND);
    state->SetDepthTestMethod((EAGL::DepthTestMethod)7);
    state->SetAlphaCompareValue(0);
    state->SetAlphaTestEnable(false);
    state->SetAlphaTestMethod((EAGL::AlphaTestMethod)7);
    pEaglDraw = new EAGL::DrawGouraud;
    pEaglDraw->Init();
    state = pEaglDraw->GetState();
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->SetAlphaBlendMode(EAGL::ABM_BLEND);
    state->SetDepthTestMethod((EAGL::DepthTestMethod)7);
    state->SetAlphaTestMethod((EAGL::AlphaTestMethod)7);
}
void CSprite::ShutdownClass() {
    g_pScreen = 0;
    pEaglDraw->~DrawGouraud();
    pEaglDrawTex->~DrawTextured();
    pEaglDraw = 0;
    pEaglDrawTex = 0;
}
void CSprite::Init(ShapeFile *input) {
    SHAPE *shape = input->first;
    offsetPtr(shape, (int)input);
    texture = new (EAGLInternal::EAGLMalloc(sizeof(EAGL::TAR), 0)) EAGL::TAR(shape);
    texture->SetClampMode((EAGL::ClampMode)0);
    ownsTexture = 1;
    scaleVertical = 0;
    scaleHorizontal = 0;
    static int count = 0;
    count++;
    width = ShapeHeader(shape).width;
    height = ShapeHeader(shape).height;
    scaleX = 1.0f;
    scaleY = 1.0f;
}
