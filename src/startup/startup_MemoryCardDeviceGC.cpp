// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern unsigned char gs_cards[2][160];
extern "C" void constructDevice(void *) __asm__("__9CMCDevice");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        unsigned char (*card)[160] = gs_cards;
        int remaining = 1;
        do {
            constructDevice(*card++);
        } while (remaining-- != 0);
    }
}
