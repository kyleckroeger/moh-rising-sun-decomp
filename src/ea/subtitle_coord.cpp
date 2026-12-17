// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "EAGLTransform.h"

// Four returned floats. COORD4 describes the observed aggregate.
static COORD4 Coord(float x, float y, float z, float w) {
    COORD4 result;
    result.x = x;
    result.y = y;
    result.z = z;
    result.w = w;
    return result;
}
