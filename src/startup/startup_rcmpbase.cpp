// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
struct SystemView {
    unsigned char state[12];
    const void *table;
};
extern SystemView systemState __asm__("_4RCMP.rcmp_sys");
extern "C" void constructSystem(SystemView *) __asm__("__Q24RCMP11RCMP_SYSTEM");
extern const unsigned char systemTable[] __asm__("_vt.Q24RCMP11RCMP_SYSTEM");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority != 65535)
        return;
    if (start) {
        constructSystem(&systemState);
    } else {
        systemState.table = systemTable;
    }
}

GAME_STARTUP("__Q24RCMP11RCMP_SYSTEM");
