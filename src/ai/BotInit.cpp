// AI-assisted partial reconstruction from GR8E69. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIBot.h"
#include "AnimatedVolume.h"
#include "SceneObjects.h"

void CBotObject::Init() {
    ((CSoldierObject *)this)->Init();
    CAnimatedVolume *volume = (CAnimatedVolume *)localVolumeType1;
    volume->radius = 1.2f;
    CVector3 center(0.0f, 0.0f, 0.9f);
    volume->center = center;
    volume->unknown_30 = (CAnimObject *)this;
    ((CAnimObject *)this)->animatedVolume = volume;
}
#endif
