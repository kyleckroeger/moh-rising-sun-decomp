// AI-assisted GR8E69 reconstruction. See docs/SceneObjects.md.
#include "SceneObjects.h"

static inline void InitPathDefaults(CStaticObject &object, float turnSlowdown) {
    object.flags.pathFlag1 = 0;
    object.collisionId = (EClsnId)-1;
    object.pathTurnSlowdown = turnSlowdown;
}

CStaticObject::CStaticObject()
    : nextFree(0), previousStatic(0), nextStatic(0), model(0), pathSpeed(0.0f), pathMaxSpeed(0.0f),
      pathAcceleration(0.0f), pathFollowTarget(0), pathFollowDistanceSquared(0.0f), pathState(0),
      script(0), motionEvent(-1), motionFrame(0),
      motionEnd(0), motionFrameCount(0), motionSpeed(0), motionStart(0), dumpAge(0.0f), motionSpeedKey(0) {
    transform.GetSlot(0);
    field_90 = 1.997999787f;
    flags.scriptMoving = 0;
    flags.scriptRotating = 0;
    flags.allowCollisionDamage = 0;
    InitPathDefaults(*this, 0.5f);
    worldVolumeType3 = 0;
    worldVolumeType0 = 0;
    localVolumeType3 = 0;
    localVolumeType0 = 0;
    scriptMoveTime = scriptRotateTime = 0.0f;
    pathState = 0;
    velocity.Zero();
    flags.dumpObject = 0;
    flags.attached = 0;
    mechFlags = 0;
    destructionTimer = 3.402823466e+38f;
    flags.motionPlaying = 0;
    flags.motionRelative = 0;
}
