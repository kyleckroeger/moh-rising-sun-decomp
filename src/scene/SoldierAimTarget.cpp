// AI-assisted partial reconstruction from GR8E69. See docs/SceneObjects.md.
#if defined(DECOMP_COMPARE)
#include "SceneObjects.h"
#include "AITargeting.h"

extern int g_bInMultiplayerMode;
extern "C" float sqrtf(float);

static inline void RotateVector(CVector3 &v, const CMatrix &m) {
    CVector3 temp;
    temp.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    temp.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    temp.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    v = temp;
}

void CSoldierObject::GetAimTarget(CVector3 &out) const {
    if (g_bInMultiplayerMode) {
        out = ((CAIObject *)aiObject)->targeting.lastSeenPosition;
        return;
    }
    ((CAIObject *)aiObject)->targeting.GetAdjustedAimTargetPosition(out);
    CVector3 offset(-0.15f, 0.0f, -0.15f);
    const CMatrix &m = ((const CAnimObject *)this)->transform;
    RotateVector(offset, m);
    CVector3 delta(out);
    delta -= m.GetPos();
    float distance = sqrtf(delta.LengthSquared());
    if (!(distance >= 2.0f))
        distance = 2.0f;
    offset *= 2.0f / distance;
    out += offset;
}
#endif
