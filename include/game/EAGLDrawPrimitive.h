#ifndef GAME_EAGL_DRAW_PRIMITIVE_H
#define GAME_EAGL_DRAW_PRIMITIVE_H
#pragma interface
#include "EAGLDraw.h"

// The explicit 0xa0 comparison is present even though it takes the default path.
namespace EAGL {
static inline void SelectPrimitiveOverlap(DrawArray& array, PrimitiveType type, int sharedVertices = 0) {
    switch ((int)type) {
    case -4:
    case 0x80:
    case PRIMITIVE_TRIANGLE_LIST:
    case 0xa8:
    case PRIMITIVE_POINT_LIST:
        array.overlap = sharedVertices;
        break;
    case PRIMITIVE_TRIANGLE_STRIP:
        sharedVertices = 2;
        array.overlap = sharedVertices;
        break;
    case 0xa0:
        sharedVertices = -1;
        array.overlap = sharedVertices;
        break;
    default:
        sharedVertices = -1;
        array.overlap = sharedVertices;
        break;
    }
}

static inline void SetPrimitiveLimits(DrawArray& array, PrimitiveType type) {
    array.primitive = type;
    array.step = 65535 - array.overlap;
    array.unknown_28 = array.batchLimit = array.step + array.overlap;
}

inline bool DrawArray::SetPrimitiveType(PrimitiveType type) {
    bool result = false;
    const int& noOverlap = 0;
    SelectPrimitiveOverlap(*this, type, noOverlap);
    if (overlap != -1) {
        SetPrimitiveLimits(*this, type);
        result = true;
    }
    return result;
}

// DrawGouraud and DrawTextured never use the status returned by the public method.
static inline void SetArrayPrimitive(DrawArray& array, PrimitiveType type) {
    SelectPrimitiveOverlap(array, type);
    if (array.overlap != -1) {
        SetPrimitiveLimits(array, type);
    }
}

} // namespace EAGL
#endif
