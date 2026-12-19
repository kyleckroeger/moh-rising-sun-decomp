#ifndef GAME_EAGL_RENDER_CONTEXT_BASE_H
#define GAME_EAGL_RENDER_CONTEXT_BASE_H
// AI-assisted view of the viewport owner. See docs/Rendering.md.
#pragma interface
#include "EAGLRenderContextPrivateBase.h"
namespace EAGL {
class RenderContextExtension;
class RenderContextBase {
  public:
    RenderContextExtension *extension;              // +0
    unsigned int unknown_4;                         // +4
    EAGLInternal::RenderContextPrivateBase *privateData; // +8
    inline RenderContextBase(RenderContextExtension *, EAGLInternal::RenderContextPrivateBase *);
    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void GetSize(float &, float &) const = 0;
    virtual ~RenderContextBase();
    ViewPort *NewViewPort();
    void DeleteViewPort(ViewPort *);
    ViewPort *GetCurrentViewPort() const;
};
}
#endif
