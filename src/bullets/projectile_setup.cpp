// AI-assisted reconstruction from GR8E69. See docs/Bullets.md.
#include "Bullet.h"
#include "SpriteDraw.h"

extern EAGL::DrawTextured *g_pTracerRenderer;
void *TLT_LoadFileNormal(const char *, int *, int);

void CProjectileBullet::InitClass(CScreen *screen) {
    g_pScreen = screen;
    g_pTracerRenderer = new (EAGLInternal::EAGLMalloc(sizeof(EAGL::DrawTextured), 0)) EAGL::DrawTextured;
    g_pTracerRenderer->Init();
    EAGL::GeoPrimState *state = g_pTracerRenderer->GetState();
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->SetAlphaBlendMode(EAGL::ABM_ADD);
    state->SetDepthTestMethod(EAGL::DTM_LEQUAL);
    state->SetAlphaCompareValue(0);
    state->SetAlphaTestMethod((EAGL::AlphaTestMethod)7);
    state->extension.SetZWritesEnable(false);

    int size = 0;
    ShapeFile *file = (ShapeFile *)TLT_LoadFileNormal("data\\tracer.gsh", &size, 0);
    if (file) {
        static EAGL::TAR tar((SHAPE *)((char *)file + (int)file->first));
        tar.SetClampMode(EAGL::CM_CLAMP);
        g_pTracerRenderer->SetTexture(&tar);
    }
}

void CProjectileBullet::ShutdownClass() {
    g_pScreen = 0;
    g_pTracerRenderer->~DrawTextured();
    g_pTracerRenderer = 0;
}
