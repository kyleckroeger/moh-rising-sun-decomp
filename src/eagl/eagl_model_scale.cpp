// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLMaterial.h"

namespace EAGLInternal {
EAGL::Transform ModelScale;

void ModelSetScale(const COORD4& scale, const COORD4& translation) {
    float (*m)[4] = ModelScale.m;
    m[0][0] = scale.x;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = translation.x;
    m[1][0] = 0.0f;
    m[1][1] = scale.y;
    m[1][2] = 0.0f;
    m[1][3] = translation.y;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = scale.z;
    m[2][3] = translation.z;
    m[3][0] = 0.0f;
    m[3][1] = 0.0f;
    m[3][2] = 0.0f;
    m[3][3] = 1.0f;
}
} // namespace EAGLInternal
