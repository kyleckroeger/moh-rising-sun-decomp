// EAGL's render contexts that draw to a texture. The class names and the two members are original; the rest of the classes
// is gone from the game.
#ifndef GAME_EAGL_TEXTURE_RENDER_CONTEXT_H
#define GAME_EAGL_TEXTURE_RENDER_CONTEXT_H
#include "VerbosityControl.h"
namespace EAGL {
class TextureRenderContext {
  public:
    static const int DEFAULT_BASE_VERBOSITY;
    static VerbosityControl sVerbosityControl;
};
class TextureRenderContextExtension {
  public:
    static const int DEFAULT_BASE_VERBOSITY;
    static VerbosityControl sVerbosityControl;
};
}
#endif
