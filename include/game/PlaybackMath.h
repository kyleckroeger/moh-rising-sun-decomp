// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#ifndef MOH_CHARACTER_PLAYBACK_MATH_H
#define MOH_CHARACTER_PLAYBACK_MATH_H
#include "EAGLTransform.h"

namespace EALA {
namespace Character {
static inline void InvertRotation(COORD4 &q) {
    float len2 = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    q.x /= -len2;
    q.y /= -len2;
    q.z /= -len2;
    q.w /= len2;
}

} // namespace Character
} // namespace EALA
#endif
