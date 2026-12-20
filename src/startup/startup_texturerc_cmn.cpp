// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "VerbosityControlInit.h"

extern VerbosityControlView textureRenderContext __asm__("_Q24EAGL20TextureRenderContext.sVerbosityControl");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        textureRenderContext.initialize(4);
    }
}

GAME_STARTUP("_Q24EAGL20TextureRenderContext.DEFAULT_BASE_VERBOSITY");
