// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLMaterial.h"

namespace EAGL {
inline void RenderMethod::IncrementArray(GXAttr attr, int count) {
    unsigned char stride = gVertexStrides[attr];
    gVertexArrays[attr] += stride * count;
    GXSetArray(attr, gVertexArrays[attr], stride);
}

void RenderMethod::IncrementArrays(int count) {
    unsigned int format, index;
    GeoPrimStateExtension::GetCurrentVertex(format, index);
    if (format & 0x0200) IncrementArray(GX_VA_POS, count);
    if (format & 0x0400) IncrementArray(GX_VA_NRM, count);
    if (format & 0x1000) IncrementArray(GX_VA_CLR0, count);
    if (format & 0x4000) IncrementArray(GX_VA_TEX0, count);
    if (format & 0x3fa000) {
        if (format & 0x2000) IncrementArray(GX_VA_CLR1, count);
        if (format & 0x8000) IncrementArray(GX_VA_TEX1, count);
        if (format & 0x10000) IncrementArray(GX_VA_TEX2, count);
        if (format & 0x20000) IncrementArray(GX_VA_TEX3, count);
        if (format & 0x40000) IncrementArray(GX_VA_TEX4, count);
        if (format & 0x80000) IncrementArray(GX_VA_TEX5, count);
        if (format & 0x100000) IncrementArray(GX_VA_TEX6, count);
        if (format & 0x200000) IncrementArray(GX_VA_TEX7, count);
    }
}
} // namespace EAGL
