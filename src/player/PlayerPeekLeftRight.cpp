// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-player.md.
#include "CameraShake.h"
#include "Shell.h"

extern "C" float sqrtf(float);
extern "C" double fabs(double);

// Vector helpers are descriptive; the component stores and the temporary follow the original.
static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Scale(CVector3 &out, const CVector3 &v, float scale) {
    out.x = v.x * scale;
    out.y = v.y * scale;
    out.z = v.z * scale;
}

static inline void TransformVector(CVector3 &out, const CMatrix &m, const CVector3 &v) {
    CVector3 result;
    result.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    result.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    result.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    out = result;
}

void CPlayerObject::PeekLeftRight() {
    if (pathBits.binoculars)
        return;
    float peek = (1.0f / 127.0f) * g_inputMgr.GetValue((unsigned char)playerIndex, 7);
    pathBits.peekStarted = 0;
    if (!((float)fabs(peek) <= 0.01f)) {
        if (!pathBits.peeking) {
            if (!pathBits.peekAllowed)
                return;
            pathBits.peekStarted = 1;
        }
        pathBits.peeking = 1;
    } else {
        if (pathBits.peeking)
            localToWorld.SetPos(peekBase);
        pathBits.peeking = 0;
    }

    peekRight = localToWorld.GetRight();
    peekYaw = yaw;
    CVector3 target;
    Scale(target, peekRight, peek);
    target += peekBase;
    CVector3 direction;
    Subtract(direction, target, localToWorld.GetPos());
    direction.z = 0.0f;
    float length = sqrtf(direction.LengthSquaredXY());
    if (!(length <= 0.1f))
        direction *= 0.04170838f / length;
    else
        direction *= 0.04170838f;

    CMatrix inverse;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    inverse.FastInverse(localToWorld);
    CVector3 local;
    TransformVector(local, inverse, direction);
    acceleration.x = local.x;
    acceleration.y = local.y;
}
