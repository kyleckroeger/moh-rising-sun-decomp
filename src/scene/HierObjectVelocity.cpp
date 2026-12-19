// AI-assisted reconstruction from GR8E69. Frontline references and changes in docs/research/frontline-schedules.md.
#include "SceneObjects.h"

#ifdef DECOMP_COMPARE
static inline CVector3 Scale(float speed, const CVector3 &v) {
    CVector3 out;
    out.x = v.x * speed;
    out.y = v.y * speed;
    out.z = v.z * speed;
    return out;
}

CVector3 CHierObject::GetWorldLinearVelocity() const {
    if (pathState > 1) {
        return CVector3(Scale(pathSpeed, transform.GetFront()));
    }
    return velocity;
}
#endif
