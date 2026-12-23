// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "AnimShapeSetup.h"

static inline void ApplySettings(AnimShape *shape, AnimShape::EState mode, float rate) {
    shape->state = mode;
    shape->frameRate = rate;
    shape->frame = -1.0f;
    shape->updateFrame = -1;
}

void AnimShape::InitByCRC(int key, EState mode, float rate) {
    AnimShape *shape = FindFromCRC(key);
    if (shape) {
        ApplySettings(shape, mode, rate);
    }
    InitParams settings;
    settings.state = mode;
    settings.frameRate = rate;
    ms_initMap[key] = settings;
}
