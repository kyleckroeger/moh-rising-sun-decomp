// AI-assisted GR8E69 linear fog query. See docs/research/particle-drawing.md.
#include "DrawContext.h"
#include "Fog.h"

#ifdef DECOMP_COMPARE
bool CDrawContext::GetFogValue(float distance, float &value) {
    value = 0.0f;
    float start = fog->start;
    float end = fog->end;
    if (fog->mode == 1)
        value = (distance - start) / (end - start);
    if (!(value >= 0.0f))
        value = 0.0f;
    if (!(value <= 1.0f))
        value = 1.0f;
    return value > 0.0f;
}
#endif
