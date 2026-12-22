// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "SceneNode.h"
#include "ListenerDirection.h"
extern "C" float atan2f(float, float);

int CalculateAzimuth(const CVector3 &position, const CPlayerObject *player) {
    int azimuth = 0;
    const ISceneNode *listener = (const ISceneNode *)player;
    CVector3 origin;
    listener->GetPosition(origin);
    CVector3 delta;
    Difference(delta, position, origin);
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
        azimuth = (unsigned short)(int)(atan2f(delta.x, delta.y) * turnsPerRadian * 65536.0f);
    }
    return azimuth;
}
