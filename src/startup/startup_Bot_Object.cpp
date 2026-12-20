// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern float PHYS_RUNSPEED, PHYS_JUMPSPEED, MP_SPEED_SCALE;
extern float BOT_RUNSPEED, BOT_WALKSPEED, BOT_JUMPSPEED;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        BOT_RUNSPEED = PHYS_RUNSPEED * MP_SPEED_SCALE;
        BOT_WALKSPEED = BOT_RUNSPEED * 0.5f;
        BOT_JUMPSPEED = PHYS_JUMPSPEED;
    }
}
