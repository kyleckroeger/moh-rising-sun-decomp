// Codex-assisted adaptation from Frontline src/game/light.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#if defined(DECOMP_COMPARE)
#include "Light.h"

static const float pointW[] __attribute__((section(".rodata.light_w"), aligned(4))) = {1.0f};

CPropertyAnimLight::CPropertyAnimLight(MOH_animatedLight_Struct *data)
    : record(data), frame(0), reverse(0) {
    CMatrixRow point;
    point.x = *(const float *)(data->core.unknown00 + 0x10);
    point.y = *(const float *)(data->core.unknown00 + 0x14);
    point.z = *(const float *)(data->core.unknown00 + 0x18);
    point.w = pointW[0];
    SetPosition((const CVector3 &)point);
    radius = data->core.field2e * 0.0625f;
}
#endif
