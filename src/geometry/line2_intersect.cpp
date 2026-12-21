// AI-assisted GR8E69 reconstruction. See docs/Geometry.md.
#include "CLine2.h"

int CLine2::Intersect(const CLine2 &other, float margin, CVector2 *out) const {
    CVector2 a = end;
    a -= start;
    CVector2 b = other.end;
    b -= other.start;
    float upper = 1.0f - margin;
    float t = (b.y * (other.start.x - start.x) + b.x * (start.y - other.start.y)) / (a.x * b.y - a.y * b.x);
    if (t < margin || t > upper) {
        return 0;
    }
    float u = (a.x * (other.start.y - start.y) + a.y * (start.x - other.start.x)) / (a.y * b.x - a.x * b.y);
    if (u < margin || !(u <= upper)) {
        return 0;
    }
    if (out) {
        a *= t;
        *out = start;
        *out += a;
    }
    return 1;
}
