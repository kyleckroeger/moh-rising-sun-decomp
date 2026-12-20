// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "VerbosityControlInit.h"

extern VerbosityControlView renderContextBase __asm__("_Q24EAGL17RenderContextBase.sVerbosityControl");
extern VerbosityControlView renderContext __asm__("_Q24EAGL13RenderContext.sVerbosityControl");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        renderContextBase.initialize(4);
        renderContext.initialize(3);
    }
}
