// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "VideoDriver.h"
#include "BigSwizzler.h"

GCHW_VD::~GCHW_VD() {
    DELETE_tBigYUVSwizzler(swizzler);
    if (frame)
        decoder->ReleaseFrame(frame);
}
