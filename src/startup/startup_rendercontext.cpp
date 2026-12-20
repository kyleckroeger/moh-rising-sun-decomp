// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "VerbosityControlInit.h"

extern VerbosityControlView renderContextExtensionBase __asm__("_Q24EAGL26RenderContextExtensionBase.sVerbosityControl");
extern VerbosityControlView renderContextExtension __asm__("_Q24EAGL22RenderContextExtension.sVerbosityControl");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        renderContextExtensionBase.initialize(4);
        renderContextExtension.initialize(3);
    }
}
