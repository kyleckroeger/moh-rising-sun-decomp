// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "LoopScreen.h"
#include "DrawContextEAGL.h"
#include "DwiNew.h"
#include "EAGLRenderContext.h"

class CViewport {
  public:
    float left, top, right, bottom, width, height;
};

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
