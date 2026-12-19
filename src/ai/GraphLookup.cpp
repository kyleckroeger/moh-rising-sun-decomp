// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIBot.h"

float CGraph::GetValue(float x) {
    if (!(x >= points[0].x))
        return points[0].y;
    for (unsigned int i = 1; i < count; ++i) {
        if (x < points[i].x) {
            float fraction = (x - points[i - 1].x) / (points[i].x - points[i - 1].x);
            return points[i - 1].y + (points[i].y - points[i - 1].y) * fraction;
        }
    }
    return points[count - 1].y;
}
#endif
