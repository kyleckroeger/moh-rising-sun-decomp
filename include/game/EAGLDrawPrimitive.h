#ifndef GAME_EAGL_DRAW_PRIMITIVE_H
#define GAME_EAGL_DRAW_PRIMITIVE_H
#pragma interface
#include "EAGLDraw.h"

// The explicit 0xa0 comparison is present even though it takes the default path.
#ifdef DECOMP_COMPARE
namespace EAGL {
inline bool DrawArray::SetPrimitiveType(PrimitiveType type) {
    bool result = false;
    switch ((int)type) {
    case -4:
    case 0x80:
    case PRIMITIVE_TRIANGLE_LIST:
    case 0xa8:
    case PRIMITIVE_POINT_LIST:
        overlap = 0;
        break;
    case PRIMITIVE_TRIANGLE_STRIP:
        overlap = 2;
        break;
    case 0xa0:
        overlap = -1;
        break;
    default:
        overlap = -1;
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
#endif
