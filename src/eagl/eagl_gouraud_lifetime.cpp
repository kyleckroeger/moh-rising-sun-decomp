// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDrawAllocation.h"
#include "EAGLDrawObject.h"

namespace EAGL {
DrawGouraud::DrawGouraud() : positions(0), colours(0), count(0),
    primitive(PRIMITIVE_POINT_LIST) {}

DrawGouraud::~DrawGouraud() {
    FreeDrawBuffer(positions);
    FreeDrawBuffer(colours);
}
} // namespace EAGL
