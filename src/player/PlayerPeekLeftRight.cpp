// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-player.md.
#ifdef DECOMP_COMPARE
#include "CameraShake.h"
#include "Shell.h"

extern "C" float sqrtf(float);
extern "C" double fabs(double);

static inline CVector3 TransformDirection(const CMatrix &m, const CVector3 &d) {
    return CVector3(d.x * m.row[0].x + d.y * m.row[1].x + d.z * m.row[2].x,
                    d.x * m.row[0].y + d.y * m.row[1].y + d.z * m.row[2].y,
                    d.x * m.row[0].z + d.y * m.row[1].z + d.z * m.row[2].z);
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
    CVector3 target(peekRight.x * peek, peekRight.y * peek, peekRight.z * peek);
    target += peekBase;
    CVector3 direction;
    CVector3 pos = localToWorld.GetPos();
    direction.x = target.x - pos.x;
    direction.y = target.y - pos.y;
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
    local = TransformDirection(inverse, direction);
    acceleration.x = local.x;
    acceleration.y = local.y;
}
#endif
