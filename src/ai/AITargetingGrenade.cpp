// AI-assisted reconstruction from GR8E69. See docs/research/ai-sight.md.
#include "AITargeting.h"
#include "AIFilterGlobal.h"

extern "C" float sqrtf(float);
float MathFunRandomRealSigned(float, float);

float CAITargeting::TestGrenadeShot(float) {
    const CVector3 &aimPoint = modifiedPosition;
    float distance = physics->position.DistanceXY(aimPoint);
    if (distance < 10.0f)
        return -1.0f;
    distance *= 0.95f;
    float height = aimPoint.z - (physics->position.z + 0.5f);
    float slopeHeight = distance * 0.5773671865f;
    if (height > slopeHeight)
        return -1.0f;
    float speed = sqrtf(distance * distance / (slopeHeight - height) * 0.001363837742f);
    float vertical = speed * 0.5773671865f;
    float duration = vertical + vertical;
    float peak = vertical * vertical * 183.3062592f;
    CVector3 start, midpoint;
    start = physics->position;
    CVector3 &origin = start;
    origin.z += 0.5f;
    midpoint.z = peak;
    midpoint.y = distance * 0.5f;
    midpoint.x = 0.0f;
    midpoint.RotateAboutZ(physics->eulerDirection.angles.z);
    midpoint += start;
    if (CAIFilterGlobal::CheckCollisionLineToEnvironment(start, midpoint, sceneNode, 0))
        return -1.0f;
    start = aimPoint;
    if (CAIFilterGlobal::CheckCollisionLineToEnvironment(midpoint, start, sceneNode, 0))
        return -1.0f;
    float error = ((float *)parameters)[3];
    if (!(error <= 2.0f))
        error = 2.0f;
    duration += MathFunRandomRealSigned(0.0f, duration * error * 0.05f);
    return duration * 600.0f;
}
