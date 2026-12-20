// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "SpriteDraw.h"
static COORD4 Coord(float x, float y, float z) {
    COORD4 out;
    out.x = x;
    out.y = y;
    out.z = z;
    out.w = 1.0f;
    return out;
}
static EAGL::Colour Color(const CColor &c) {
    EAGL::Colour out;
    out.packed = (c.r << 24) | (c.g << 16) | (c.b << 8) | c.a;
    return out;
}
