// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDrawEdit.h"

namespace EAGL {
void DrawGouraud::End() {
    array.EndEdit();
    InternalFlush();
    if (primitive == PRIMITIVE_TRIANGLE_STRIP || (int)primitive == 0xb0)
        InternalFlush();
}

void DrawGouraud::AddVertex(const COORD3& position, const Colour& colour) {
    if (count == 192) {
        array.EndEdit();
        InternalFlush();
        array.BeginEdit();
        switch ((int)primitive) {
        case PRIMITIVE_TRIANGLE_STRIP:
            AddVertex(positions[190], colours[190]);
            AddVertex(positions[191], colours[191]);
            break;
        case 0xb0:
            AddVertex(positions[191], colours[191]);
            break;
        }
    }
    positions[count] = position;
    colours[count] = colour;
    ++count;
}
} // namespace EAGL
