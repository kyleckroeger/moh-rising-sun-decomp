#ifndef GAME_GCHW_FRAME_H
#define GAME_GCHW_FRAME_H
#include <dolphin/gx/GXTexture.h>
#include "EAShape.h"
#include "Rcmp.h"

namespace {

static inline GXTexObj *Texture(void *storage, int index) {
    return ((GXTexObj *)storage) + index;
}
}

#endif
