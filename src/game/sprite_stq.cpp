// A fragment of the original sprite code: texture coordinates scaled to a sprite. Names come from the symbol table; the
#include "Sprite.h"
// return type's name and the scale members are inferred.
struct _spritepolyvert {
    float s, t;
};
struct COORD4 {
    float x, y, z, w;
};
COORD4 CSprite::STQ(float s, float t) const {
    COORD4 coord;
    coord.x = s * scaleX;
    coord.y = t * scaleY;
    coord.z = 1.0f;
    coord.w = 1.0f;
    return coord;
}

COORD4 CSprite::STQ(const _spritepolyvert &vertex) const {
    COORD4 coord;
    coord.x = vertex.s * scaleX;
    coord.y = vertex.t * scaleY;
    coord.z = 1.0f;
    coord.w = 1.0f;
    return coord;
}
