// EAGL's texturerc.cpp for every platform. Nothing but the message level of TextureRenderContext is left of it: the game
// renders to textures through DeviceExtension. See docs/Startup.md.
#include "EAGLTextureRenderContext.h"

namespace EAGL {
// The startup function is named after this constant.
const int TextureRenderContext::DEFAULT_BASE_VERBOSITY = 0;
VerbosityControl TextureRenderContext::sVerbosityControl(4);
}
