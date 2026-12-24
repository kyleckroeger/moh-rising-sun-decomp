// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AIAim.h"

void CAILaggedVector::Update(const CVector3 &position, const CVector3 &, float) {
    // Opaque stack storage outside the eight-byte linkage area. Local types are unknown.
    unsigned char frameStorage[72 - 8];
    value.Set(position.x, position.y, position.z);
}
