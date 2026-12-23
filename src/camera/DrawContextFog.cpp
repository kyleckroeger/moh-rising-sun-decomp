// AI-assisted GR8E69 linear fog query. See docs/research/particle-drawing.md.
#include "DrawContext.h"
#include "Fog.h"

#ifdef DECOMP_COMPARE
bool CDrawContext::GetFogValue(float distance, float &value) {
    float bound = 0.0f;
    value = bound;
    float start = fog->start;
    float end = fog->end;
    if (fog->mode == 1)
        value = (distance - start) / (end - start);
    if (!(value >= 0.0f))
        value = bound;
    bound = 1.0f;
    if (!(value <= bound))
        value = bound;
    return value > 0.0f;
}
#endif
