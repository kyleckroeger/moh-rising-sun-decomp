// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "LoopScreen.h"
#include "EAGLRenderContext.h"
#include "DrawContext.h"

extern "C" void *DWI_alloc(const char *, int, int);

class CViewport {
  public:
    float left, top, right, bottom, width, height;
};

// The draw context's allocation request and the two viewport operations
// establish the size and viewport word. The other trailing fields are unknown.
class CDrawContextEAGL : public CDrawContext {
  public:
    CDrawContextEAGL(const CCamera &, const CViewport &, const CScreen &, EAGL::ViewPort *, float);
    virtual ~CDrawContextEAGL();
    void Begin(int);
    void End();
    void ClearZBuffer();
    int IsSphereVisible(const COORD3 &, float);
    void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }
    unsigned char unknown228[12];
    EAGL::ViewPort *viewPort;
    unsigned char unknown238[8];
};
typedef char DrawContextSizeCheck[sizeof(CDrawContextEAGL) == 576 ? 1 : -1];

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
        CDrawContext *draw = new ("source/Screen.cpp:1413")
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
