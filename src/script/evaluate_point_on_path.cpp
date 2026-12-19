// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "AIFilterGlobal.h"
#include "AISplinePath.h"

// The caller supplies an existing path and a fraction within its segment range.
static void EvaluatePointOnPath(int id, float fraction, CVector3 &point) {
    CAISplinePathManager *manager = g_aigAIFilterGlobalObject.splineManager;
    unsigned int i;
    for (i = 0; i < manager->pathCount && manager->paths[i].id != id; ++i) {}
    CAISplinePath *path = &manager->paths[i];
    fraction *= path->lastSegment;
    int index = (int)fraction;
    path->segments[index].Expand(fraction - index, point);
}
