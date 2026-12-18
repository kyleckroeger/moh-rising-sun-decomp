// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDrawInline.h"
#include "EAGLDrawNames.h"

namespace EAGL {
void DrawTextured::SetTexture(TAR* texture) {
    InternalFlush();
    array.SetVar("Texture", texture, 0, -1);
}
} // namespace EAGL
