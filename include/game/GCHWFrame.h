#ifndef GAME_GCHW_FRAME_H
#define GAME_GCHW_FRAME_H
#include <dolphin/gx/GXTexture.h>

// Inferred views of the fields used by the GameCube video driver.
namespace {
struct FrameImage {
    unsigned char unknown00[4];
    short width, height;
    unsigned char unknown08[4];
    unsigned int flags;
};
struct FrameView {
    unsigned char unknown00[4];
    FrameImage *image;
};

static inline GXTexObj *Texture(void *storage, int index) {
    return ((GXTexObj *)storage) + index;
}
}

#endif
