// AI-assisted GR8E69 linear fog query. See docs/research/particle-drawing.md.
#include "DrawContext.h"
#include "Fog.h"

bool CDrawContext::GetFogValue(float distance, float &value) {
    value = 0.0f;
    float start = fog->start;
    float end = fog->end;
    if (fog->mode == 1)
        value = (distance - start) / (end - start);
    float bound = 0.0f;
    if (!(value >= bound))
        value = bound;
    bound = 1.0f;
    if (!(value <= bound))
        value = bound;
    bound = 0.0f;
    return value > bound;
}
