// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

struct ColourView {
    signed char red, green, blue, alpha;
};
extern ColourView grey __asm__("_6CFader.GREY");
extern ColourView black __asm__("_6CFader.BLACK");
extern ColourView white __asm__("_6CFader.WHITE");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        black.red = 0;
        black.green = 0;
        black.blue = 0;
        black.alpha = -1;

        white.red = -1;
        white.green = -1;
        white.blue = -1;
        white.alpha = -1;

        grey.red = -128;
        grey.green = -128;
        grey.blue = -128;
        grey.alpha = -1;
    }
}

GAME_STARTUP("__6CFader");
