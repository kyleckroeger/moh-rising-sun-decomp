// AI-assisted adaptation of CC0 Frontline source/research, checked against GR8E69.
// Provenance, target changes and validation: docs/research/collision-batch.md.

#include "Box.h"
#include "Camera.h"
#include "CollisionMath.h"
#include "DrawContext.h"

int CVolBox::TestVisibility(CDrawContext &context) const {
    const CPlane *plane = context.sceneCamera->frustum.planes;
    context.clipFlags = 0;
    for (int i = 0; i < 6; ++i, ++plane) {
        float d = VisibilityDot(plane->normal, center) - plane->distance;
        d -= (float)fabs(halfSize[0] * VisibilityDot(axisX, plane->normal));
        d -= (float)fabs(halfSize[1] * VisibilityDot(axisY, plane->normal));
        d -= (float)fabs(halfSize[2] * VisibilityDot(axisZ, plane->normal));
        if (!(d <= 0.0f))
            return 0;
    }
    return 1;
}
