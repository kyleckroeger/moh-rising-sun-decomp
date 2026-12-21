// AI-assisted GR8E69 reconstruction. See docs/Geometry.md.
#include <math.h>

static bool boxcapsule_testaxis(float offset, float delta, float extent, float radius) {
    if (!((float)fabs(delta) <= 0.00001f)) {
        if (!(delta <= 0.0f)) {
            if (!(offset <= 0.0f)) return offset - radius > extent;
            return offset + delta + radius < -extent;
        }
        if (!(offset <= 0.0f)) return offset + delta - radius > extent;
        return offset + radius < -extent;
    }
    return (float)fabs(offset) - radius > extent;
}
