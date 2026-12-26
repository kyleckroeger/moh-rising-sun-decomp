#ifndef GAME_EAGL_RENDER_CONTEXT_BASE_H
#define GAME_EAGL_RENDER_CONTEXT_BASE_H
// AI-assisted view of the viewport owner. See docs/Rendering.md.
#include "EAGLRenderContextPrivateBase.h"
#include "VerbosityControl.h"
namespace EAGL {
class RenderContextExtension;
class RenderContextBase {
  public:
    RenderContextExtension *extension;              // +0
    int skipped; // +4: inferred. Device::DeleteRenderContext passes over a context that has it set.
    EAGLInternal::RenderContextPrivateBase *privateData; // +8
    RenderContextBase(RenderContextExtension *, EAGLInternal::RenderContextPrivateBase *);
    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void GetSize(float &, float &) const = 0;
    virtual ~RenderContextBase();
    ViewPort *NewViewPort();
    void DeleteViewPort(ViewPort *);
    ViewPort *GetCurrentViewPort() const;
    static VerbosityControl sVerbosityControl;
};
}
#endif
