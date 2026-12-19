// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"

using namespace EAGL;
using namespace EAGLInternal;

DynamicModel::~DynamicModel() {
    if (primitives)
        EAGLFree(primitives, capacity * sizeof(GeoPrim*));
    primitives = 0;
    if (arrays) {
        for (int i = 0; i < count; ++i) {
            delete arrays[i];
            arrays[i] = 0;
        }
        EAGLFree(arrays, capacity * sizeof(DrawArray*));
    }
    arrays = 0;
}

void DynamicModel::SetModelMatrix(const MATRIX4& matrix) {
    transform = matrix;
}
