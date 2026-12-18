// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLMaterial.h"

namespace EAGL {
void RenderMethod::SetArray(GXAttr attr, void* ptr, unsigned char stride) {
    GXSetArray(attr, ptr, stride);
    gVertexArrays[attr] = (unsigned char*)ptr;
    gVertexStrides[attr] = stride;
}
} // namespace EAGL
