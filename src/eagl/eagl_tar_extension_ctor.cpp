// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "TARExtension.h"

namespace EAGL {
TARExtension::TARExtension() {
    shape = 0;
    numMipmaps = 0;
    filterMode = FM_BILINEAR;
    mipmapMode = MMM_LINEAR;
    lodBias = 0.0f;
    clampU = GX_REPEAT;
    clampV = GX_REPEAT;
    lodBiasClamp = 0;
    usesPalette = false;
}
} // namespace EAGL
