// AI-assisted reconstruction from GR8E69. Frontline references and changes in docs/research/frontline-schedules.md.
#include "SceneObjects.h"

static inline void SetScaled(CVector3 &out, const CVector3 &v, float scale) {
    out.x = v.x * scale;
    out.y = v.y * scale;
    out.z = v.z * scale;
}

CVector3 CHierObject::GetWorldLinearVelocity() const {
    if (pathState > 1) {
        CVector3 pathVelocity;
        SetScaled(pathVelocity, transform.GetFront(), pathSpeed);
        return pathVelocity;
    }
    return velocity;
}
