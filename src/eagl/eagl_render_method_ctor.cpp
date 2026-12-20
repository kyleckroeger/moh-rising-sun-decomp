// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "EAGLDraw.h"

namespace EAGL {
RenderMethod::RenderMethod(Draw function, char **names, int *sizes, char *label)
    : draw(function), fieldNames(names), fieldSizes(sizes), name(label), next(0) {
    next = EAGLInternal::gpRenderMethodList;
    EAGLInternal::gpRenderMethodList = this;
}
} // namespace EAGL
