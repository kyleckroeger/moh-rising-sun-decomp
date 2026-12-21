// AI-assisted partial GR8E69 reconstruction. See docs/Animation.md.
#ifdef DECOMP_COMPARE
#include "AnimShapeSetup.h"

void AnimShape::InitByCRC(int key, EState mode, float rate) {
    AnimShape *shape = FindFromCRC(key);
    if (shape) {
        shape->state = mode;
        shape->frameRate = rate;
        shape->updateFrame = -1;
        shape->frame = -1.0f;
    }
    InitParams settings;
    settings.state = mode;
    settings.frameRate = rate;
    ms_initMap[key] = settings;
}

#endif
