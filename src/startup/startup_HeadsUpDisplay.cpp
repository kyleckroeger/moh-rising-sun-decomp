// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
struct RadarEntryView {
    unsigned char prefix[12];
    float w;
    unsigned char rest[16];
};
extern RadarEntryView radar[8] __asm__("_15CHeadsUpDisplay.radarObjects");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        RadarEntryView *p = radar;
        for (int i = 0; i < 8; ++i, ++p)
            p->w = 1.0f;
    }
}

GAME_STARTUP("g_pAlliedIcon");
