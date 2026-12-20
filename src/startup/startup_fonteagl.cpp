// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern unsigned char saveState[60] __asm__("_Q24EAGL8EAGLFont.savestate");
extern "C" void constructState(void *) __asm__("__Q24EAGL12GeoPrimState");
extern "C" void destroyState(void *, int) __asm__("_._Q24EAGL12GeoPrimState");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority != 65535)
        return;
    if (start) {
        constructState(saveState);
    } else {
        destroyState(saveState, 2);
    }
}
