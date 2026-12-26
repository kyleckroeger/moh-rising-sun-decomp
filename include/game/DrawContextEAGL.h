// AI-assisted reconstruction from GR8E69. The draw context for the EAGL renderer. Method names come from the symbols; the
// allocation request in Screen.cpp and the viewport operations establish the size and the viewport word. The other trailing
// fields are unknown.
#ifndef GAME_DRAW_CONTEXT_EAGL_H
#define GAME_DRAW_CONTEXT_EAGL_H
#include "DrawContext.h"
#include "EAGLRenderContext.h"

class CScreen;
class CViewport;
class CDrawContextEAGL : public CDrawContext {
  public:
    CDrawContextEAGL(const CCamera &, const CViewport &, const CScreen &, EAGL::ViewPort *, float);
    virtual ~CDrawContextEAGL();
    void BeginDraw(bool clear);
    void EndDraw();
    void ClearZBuffer();
    bool IsSphereInView(const CVector3 &, float);
    static void InitClass();
    static void ShutdownClass();
    unsigned char unknown228[8];
    float unknown230; // The constructor's last argument.
    EAGL::ViewPort *viewPort;
    unsigned char unknown238[8];
};
typedef char DrawContextSizeCheck[sizeof(CDrawContextEAGL) == 576 ? 1 : -1];
#endif
