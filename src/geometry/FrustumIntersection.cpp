// AI-assisted GR8E69 reconstruction. See docs/Geometry.md.
// The arithmetic follows CPlane::GetIntersection, with an unbounded parameter.
#include "Frustum.h"
#include "CLine3.h"
#include <math.h>

static inline CVector3 StartCopy(const CLine3 &line) { return CVector3(line.start); }
static inline CVector3 DirectionCopy(const CLine3 &line) { return CVector3(line.direction); }

static inline void SetScaled(CVector3 &out, const CVector3 &v, float scale) {
    out.x = v.x * scale;
    out.y = v.y * scale;
    out.z = v.z * scale;
}

bool FindIntersection(const CPlane &plane, const CLine3 &line, CVector3 &point) {
    CVector3 direction;
    direction = DirectionCopy(line);
    const CVector3 &d = direction;
    const CVector3 &n = plane.normal;
    float denominator = n.x * d.x + n.y * d.y;
    denominator += n.z * d.z;
    float numerator;
    {
        CVector3 start(line.start);
        numerator = n.x * start.x + n.y * start.y;
        numerator += n.z * start.z;
    }
    float t;
    float absolute = fabs(denominator);
    if (!(absolute <= line.CachedLength() * 0.00174532796f)) {
        t = (plane.distance - numerator) / denominator;
    } else {
        float limit = sqrtf(StartCopy(line).LengthSquared()) * 0.00174532796f;
        if (!((float)fabs(numerator) <= limit))
            t = -1.0f;
        else
            t = 1.0f;
    }
    SetScaled(point, direction, t);
    point += StartCopy(line);
    return true;
}
