// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-player.md.
#include "CameraShake.h"
#include "Capsule.h"

static inline void SetCapsuleEndpoints(CVector3 &start, CVector3 &end, float height) {
    start.y = start.z = 0.0f;
    end.z = height;
    end.y = end.x = start.x = 0.0f;
}

static inline void Lift(CVector3 &v, float z, float height) {
    v.z = z;
    if (!(v.z <= height)) v.z = height;
}

void CPlayerObject::UpdateHeight(float dt) {
    float height = field_28c * dt + field_270;
    if (!(height <= 1.1f)) {
        pathBits.crouching = 0;
        height = 1.1f;
    } else if (!(height >= 0.5f)) {
        pathBits.crouching = 0;
        height = 0.5f;
    }
    CVector3 start;
    CVector3 end;
    SetCapsuleEndpoints(start, end, height);
    if (pathBits.peeking) {
        Lift(start, ((CVolCapsule *)localVolume)->radius * 0.5f, height);
    }
    ((CVolCapsule *)localVolume)->line = CLine3(start, end);
}
