// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern "C" void *memset(void *, int, unsigned int, ...);
struct CoverPointView {
    float x, y, z, w;
    short index;
    unsigned char unknown[14];
    void initialize() {
        memset(this, 0, sizeof(*this));
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        w = 1.0f;
        index = -1;
    }
};
extern CoverPointView g_CoverPt;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        g_CoverPt.initialize();
    }
}

GAME_STARTUP("g_ftPeekReachedDistSq");
