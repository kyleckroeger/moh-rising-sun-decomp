#ifndef GAME_EAGL_DRAW_PRIMITIVE_H
#define GAME_EAGL_DRAW_PRIMITIVE_H
#pragma interface
#include "EAGLDraw.h"

// The explicit 0xa0 comparison is present even though it takes the default path.
namespace EAGL {
inline bool DrawArray::SetPrimitiveType(PrimitiveType type) {
    bool result = false;
    int sharedVertices = 0;
    switch ((int)type) {
    case -4:
    case 0x80:
    case PRIMITIVE_TRIANGLE_LIST:
    case 0xa8:
    case PRIMITIVE_POINT_LIST:
        overlap = sharedVertices;
        break;
    case PRIMITIVE_TRIANGLE_STRIP:
        sharedVertices = 2;
        overlap = sharedVertices;
        break;
    case 0xa0:
        sharedVertices = -1;
        overlap = sharedVertices;
        break;
    default:
        sharedVertices = -1;
        overlap = sharedVertices;
        break;
    }
    if (overlap != -1) {
        primitive = type;
        step = 65535 - overlap;
        unknown_28 = batchLimit = step + overlap;
        result = true;
    }
    return result;
}

} // namespace EAGL
#endif
