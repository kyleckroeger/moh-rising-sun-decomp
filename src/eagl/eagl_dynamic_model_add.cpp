// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"

using namespace EAGL;
using namespace EAGLInternal;

extern "C" void* memset(void*, int, unsigned int);

int DynamicModel::AddGeoPrim(GeoPrim* primitive) {
    if (count >= capacity) {
        int oldCapacity = capacity;
        if (capacity < 16)
            capacity = 16;
        else
            capacity *= 2;
        GeoPrim** newPrimitives =
            (GeoPrim**)EAGLMalloc(capacity * sizeof(GeoPrim*), "Dynamic Model Geoprim list");
        for (int i = 0; i < count; ++i)
            newPrimitives[i] = primitives[i];
        if (primitives)
            EAGLFree(primitives, oldCapacity * sizeof(GeoPrim*));
        primitives = newPrimitives;

        // This unused spelling sits between the two referenced allocation labels.
        static const char alternateLabel[32] = "Dynamic Model DrawArray list";
        DrawArray** newArrays =
            (DrawArray**)EAGLMalloc(capacity * sizeof(DrawArray*), "Dynamic Model Draw Array list");
        memset(newArrays, 0, capacity * sizeof(DrawArray*));
        for (int j = 0; j < count; ++j)
            newArrays[j] = arrays[j];
        if (arrays)
            EAGLFree(arrays, oldCapacity * sizeof(DrawArray*));
        arrays = newArrays;
    }
    primitives[count++] = primitive;
    return count - 1;
}
