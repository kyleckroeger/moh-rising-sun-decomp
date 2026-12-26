// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDrawAllocation.h"
#include "EAGLDrawObject.h"

namespace EAGL {
DrawTextured::DrawTextured() : positions(0), colours(0), texcoords(0), count(0),
    primitive(PRIMITIVE_TRIANGLE_STRIP) {}

DrawTextured::~DrawTextured() {
    FreeDrawBuffer(positions);
    FreeDrawBuffer(colours);
    FreeDrawBuffer(texcoords);
}
} // namespace EAGL
