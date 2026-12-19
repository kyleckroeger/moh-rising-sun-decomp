// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SceneObjects.h"
extern "C" float sqrtf(float);
extern "C" int printf(const char *, ...);

float GetStaticObjSpeed(CStaticObject *object) {
    if (object->pathState > 1)
        return object->pathSpeed;
    return sqrtf(object->velocity.LengthSquared());
}

float GetStaticObjSpeedRelativeToPlayer(CStaticObject *object) {
    float speed = 0.0f;
    if (object) {
        CVector3 velocity = ((ISceneNode *)object)->GetWorldLinearVelocity();
        CVector3 playerVelocity;
        playerVelocity = ((ISceneNode *)g_scene.GetPlayer(0))->GetWorldLinearVelocity();
        CVector3 relative = velocity;
        relative -= playerVelocity;
        speed = sqrtf(relative.LengthSquared());
    } else {
        printf("Non static object calling GetSpeedRelativeToPlayer()! \n");
    }
    return speed;
}
