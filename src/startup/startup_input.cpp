// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern unsigned char g_inputMgr[9236];
extern "C" void constructCInputManager(void *) __asm__("__13CInputManager");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        constructCInputManager(g_inputMgr);
    }
}

GAME_STARTUP("g_bPadInput_RampFromZero");
