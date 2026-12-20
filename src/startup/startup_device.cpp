// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "VerbosityControlInit.h"

extern VerbosityControlView deviceExtension __asm__("_Q24EAGL15DeviceExtension.sVerbosityControl");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        deviceExtension.initialize(3);
    }
}
