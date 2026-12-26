// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "AnimatedVolume.h"
#include "SceneObjects.h"

static inline CAnimatedVolume *SetVolumeRadius(CAnimatedVolume *v, float radius) {
    v->radius = radius;
    return v;
}

void CBotObject::Init() {
    ((CSoldierObject *)this)->CSoldierObject::Init();
    CAnimatedVolume *volume = SetVolumeRadius((CAnimatedVolume *)localVolumeType1, 1.2f);
    CVector3 center(0.0f, 0.0f, 0.9f);
    volume->center = center;
    volume->unknown_30 = (CAnimObject *)this;
    ((CAnimObject *)this)->animatedVolume = volume;
}
