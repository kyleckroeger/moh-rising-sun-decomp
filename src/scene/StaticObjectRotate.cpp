// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "BasisRotation.h"

void CStaticObject::RotateFromScript(const CVector3 &velocity, const CVector3 &distance, EBSEventEnum event) {
    CVector3 speed;
    CVector3 &rate = speed;
    CVector3 angle;
    rate = velocity;
    angle = distance;
    flags.scriptRotating = 1;
    speed.x = -speed.x;
    speed.y = -speed.y;
    rate.z = -rate.z;
    angle.x = -angle.x;
    angle.y = -angle.y;
    angle.z = -angle.z;
    scriptRotateEvent = event;
    scriptRotateTime = CalculateMovementTime(rate, angle);
    CMatrix rotation;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    rotation.BuildRotX(speed.x);
    RotateRoll(rotation, speed.y);
    RotateYaw(rotation, rate.z);
    scriptRotationDelta.SetFromMatrix(rotation);
    pathPosition = transform.GetPos();
}
