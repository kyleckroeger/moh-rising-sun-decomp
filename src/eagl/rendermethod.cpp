// EAGL's render-method registry, and the vertex arrays that a method's display lists read. See docs/Rendering.md.
#include "EAGLDraw.h"

namespace EAGL {
int GeoPrim::gLastIdentifier = 0;
int GeoPrim::gLastCompBlockIdx = -1;
void (*RenderMethod::gCleanUpFunction)() = 0;
// These 36 zero bytes stand here in the original. Nothing refers to them, and the symbol table has lost their name.
unsigned int RenderMethod::gUnknown[9] = {0};
unsigned char *RenderMethod::gVertexArrays[26] = {0};
unsigned char RenderMethod::gVertexStrides[26] = {0};
}

namespace EAGLInternal {
EAGL::Transform ModelScale;

void ModelSetScale(const COORD4& scale, const COORD4& translation) {
    ModelScale.m[0][0] = scale.x;
    ModelScale.m[0][1] = 0.0f;
    ModelScale.m[0][2] = 0.0f;
    ModelScale.m[0][3] = translation.x;
    ModelScale.m[1][0] = 0.0f;
    ModelScale.m[1][1] = scale.y;
    ModelScale.m[1][2] = 0.0f;
    ModelScale.m[1][3] = translation.y;
    ModelScale.m[2][0] = 0.0f;
    ModelScale.m[2][1] = 0.0f;
    ModelScale.m[2][2] = scale.z;
    ModelScale.m[2][3] = translation.z;
    ModelScale.m[3][0] = 0.0f;
    ModelScale.m[3][1] = 0.0f;
    ModelScale.m[3][2] = 0.0f;
    ModelScale.m[3][3] = 1.0f;
}
}

namespace EAGL {
RenderMethod::RenderMethod(Draw function, char **names, int *sizes, char *label)
    : draw(function), fieldNames(names), fieldSizes(sizes), name(label), next(0) {
    next = EAGLInternal::gpRenderMethodList;
    EAGLInternal::gpRenderMethodList = this;
}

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

void RenderMethod::SetArray(GXAttr attr, void *ptr, unsigned char stride) {
    GXSetArray(attr, ptr, stride);
    gVertexArrays[attr] = (unsigned char *)ptr;
    gVertexStrides[attr] = stride;
}

int GeoPrim::Optimize(int) {
    return 1;
}
}
