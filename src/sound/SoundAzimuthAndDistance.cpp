// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SceneNode.h"
#include "ListenerDirection.h"
extern int g_bDisableSound;
extern "C" float sqrtf(float);
extern "C" float atan2f(float, float);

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
        if (!(delta.LengthSquaredXY() <= 0.0001f)) {
            const float turnsPerRadian = 1.0f / 6.283185307179586f;
            *azimuth = (unsigned short)(int)(atan2f(delta.x, delta.y) * turnsPerRadian * 65536.0f);
        } else
            *azimuth = 0;
    }
}
