// AI-assisted adaptation of CC0 Frontline source/research, checked against GR8E69.
// Provenance, target changes and validation: docs/research/collision-batch.md.

#include "CollisionVector.h"

enum EAxis { AxisUnknown = 0 };
static bool BoxBoxTest(float extent, float projection, EAxis axis, float &depth, float &sign,
                       EAxis &bestAxis) {
    float d = (float)fabs(projection) - extent;
    if (CollisionClassify(d) == 2) {
        if (!(d >= depth)) {
            depth = d;
            sign = CollisionSign(projection);
            bestAxis = axis;
        }
        return true;
    }
    return false;
}
