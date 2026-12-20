// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

extern unsigned char partition[48] __asm__("_19CPlayerWeaponObject.m_partitionT11Hopper");
extern "C" void constructPartition(void *) __asm__("__Q44EALA9Character8Skeleton9Partition");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        constructPartition(partition);
    }
}
