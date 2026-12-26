#ifndef GAME_EAGL_RENDER_CONTEXT_PRIVATE_BASE_H
#define GAME_EAGL_RENDER_CONTEXT_PRIVATE_BASE_H
// AI-assisted runtime view; see docs/Rendering.md. The class and method names come from the symbol
// table; member names are inferred from use.
namespace EAGL {
class RenderContext;
class RenderContextBase;
class ViewPort;
}
namespace EAGLInternal {
class RenderContextPrivateBase {
  public:
    EAGL::RenderContextBase *next; // The device's list of contexts.
    EAGL::RenderContext *context;
    EAGL::ViewPort *currentViewPort;
    EAGL::ViewPort *firstViewPort;
    RenderContextPrivateBase(EAGL::RenderContext *);
    virtual ~RenderContextPrivateBase();
    void SetCurrentViewPort(EAGL::ViewPort *);
};
}
#endif
