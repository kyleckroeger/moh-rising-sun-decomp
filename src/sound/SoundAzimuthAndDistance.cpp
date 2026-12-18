// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#if defined(DECOMP_COMPARE)
#include "SceneNode.h"
#include "CMatrix.h"
extern int g_bDisableSound;
extern "C" float sqrtf(float);
extern "C" float atan2f(float, float);

static inline void Difference(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void RotateDirection(CVector3 &out, const CVector3 &v, const CMatrix &m) {
    out.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    out.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    out.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
}

void GetAzimuthAndDistance(const CVector3 &position, const CPlayerObject *player,
                           unsigned short *azimuth, unsigned short *distance) {
    if (g_bDisableSound)
        return;
    const ISceneNode *listener = (const ISceneNode *)player;
    CVector3 origin;
    listener->GetPosition(origin);
    CVector3 delta;
    Difference(delta, position, origin);
    if (distance)
        *distance = (unsigned short)sqrtf(delta.LengthSquared());
    if (azimuth) {
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        CMatrix world;
        listener->GetTMLocalToWorld(world);
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        CMatrix inverse;
        inverse.FastInverse(world);
        CVector3 rotated;
        RotateDirection(rotated, delta, inverse);
        delta = rotated;
        delta.z = 0.0f;
        if (!(delta.LengthSquaredXY() <= 0.0001f))
            *azimuth = (unsigned short)(int)(atan2f(delta.x, delta.y) * (1.0f / 6.283185307179586f) * 65536.0f);
        else
            *azimuth = 0;
    }
}
#endif
