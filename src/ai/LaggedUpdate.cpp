// AI-assisted partial GR8E69 reconstruction. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIAim.h"

void CAILaggedVector::Update(const CVector3 &position, const CVector3 &, float) {
    value.Set(position.x, position.y, position.z);
}
#endif
