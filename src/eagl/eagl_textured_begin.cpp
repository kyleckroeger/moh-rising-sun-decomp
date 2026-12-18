// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#ifdef DECOMP_COMPARE
#include "EAGLDrawEdit.h"
#include "EAGLDrawPrimitive.h"

namespace EAGL {
void DrawTextured::Begin(PrimitiveType type) {
    if (type != primitive) {
        InternalFlush();
        primitive = type;
        array.SetPrimitiveType(primitive);
        state.SetPrimitiveType(primitive);
    }
    array.BeginEdit();
}
} // namespace EAGL
#endif
