// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-player.md.
#include "CameraShake.h"
#include "Capsule.h"

static inline void Assign(CVolCapsule &capsule, const CLine3 &line) { capsule.line = line; }

void CPlayerObject::StartPlayerCrouched() {
    pathBits.crouched = 1;
    pathBits.crouching = 0;
    field_270 = 0.0f;
    Assign(*(CVolCapsule *)localVolume, CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, field_270)));
    ((CVolCapsule *)worldVolume)->CVolCapsule::TransformedCopy(*(IVolume *)localVolume, localToWorld);
}
