// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "SpriteDraw.h"
static COORD4 Coord(const _spritepolyvert &v) {
    COORD4 out;
    out.x = v.x;
    out.y = v.y;
    out.z = v.z;
    out.w = 1.0f;
    return out;
}
static EAGL::Colour Color(const _spritepolyvert &v) {
    EAGL::Colour out;
    out.packed = (v.color.r << 24) | (v.color.g << 16) | (v.color.b << 8) | v.color.a;
    return out;
}
