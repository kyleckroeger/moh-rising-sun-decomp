// AI-assisted GR8E69 reconstruction. See docs/SceneObjects.md.
#include "StaticConstruction.h"

static inline void InitPathDefaults(CStaticObject &object, float turnSlowdown) {
    object.pathFlag1 = 0;
    object.collisionId = -1;
    object.pathTurnSlowdown = turnSlowdown;
}

CStaticObject::CStaticObject()
    : field_40(0), field_44(0), field_48(0), model(0), pathSpeed(0.0f), pathMaxSpeed(0.0f),
      pathAcceleration(0.0f), pathFollowTarget(0), pathFollowDistanceSquared(0.0f), pathState(0),
      script(0), drawEnabled(1), playReverse(0), unknown_20(0), motionEvent(-1), motionFrame(0),
      motionEnd(0), motionFrameCount(0), motionSpeed(0), motionStart(0), dumpAge(0.0f), motionSpeedKey(0) {
    transform.GetSlot(0);
    field_90 = 1.997999787f;
    scriptMoving = 0;
    scriptRotating = 0;
    allowCollisionDamage = 0;
    InitPathDefaults(*this, 0.5f);
    world3 = 0;
    world0 = 0;
    local3 = 0;
    local0 = 0;
    scriptMoveTime = scriptRotateTime = 0.0f;
    pathState = 0;
    velocity.Zero();
    dumpObject = 0;
    attached = 0;
    mechFlags = 0;
    destructionTimer = 3.402823466e+38f;
    motionPlaying = 0;
    unknown_20 = 0;
}
