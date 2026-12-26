// EAGL's texturerc.cpp for the GameCube. Nothing but the message level of TextureRenderContextExtension is left of it.
// See docs/Startup.md.
#include "EAGLTextureRenderContext.h"

namespace EAGL {
const int TextureRenderContextExtension::DEFAULT_BASE_VERBOSITY = 4;
VerbosityControl TextureRenderContextExtension::sVerbosityControl __attribute__((section(".data"))) = DEFAULT_BASE_VERBOSITY;
}
