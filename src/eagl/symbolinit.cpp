// The viewport matrices that a model's symbols can name. See docs/Rendering.md.
#include "EAGLDraw.h"

namespace EAGLInternal {
extern MATRIX4 gGlobalProjectionMatrix;
}

namespace EAGL {
void SymbolInit() {
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpProjectionMatrix", &EAGLInternal::gGlobalProjectionMatrix);
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpViewMatrix", &EAGLInternal::gGlobalViewMatrix);
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpModelMatrix", &EAGLInternal::gGlobalModelMatrix);
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpModelViewMatrix", &EAGLInternal::gGlobalModelViewMatrix);
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpViewProjectionMatrix", &EAGLInternal::gGlobalViewProjectionMatrix);
    DynamicLoader::RegisterVar("EAGL::ViewPort::gpModelViewProjectionMatrix", &EAGLInternal::gGlobalModelViewProjectionMatrix);
}
} // namespace EAGL
