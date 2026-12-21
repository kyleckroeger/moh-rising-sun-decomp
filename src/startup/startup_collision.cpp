// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "Volume.h"
#include "StartupPool.h"
#include "StartupStorage.h"

static unsigned char g_aClsnContacts[300 * sizeof(SClsnContact)] __attribute__((aligned(16)));
extern StartupPool<SClsnContact> contactPool __asm__("_10CCollision.ms_contactPool");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        unsigned char *slot = g_aClsnContacts;
        int remaining = 299;
        do {
            new (StartupStorage(*slot)) SClsnContact;
            slot += sizeof(SClsnContact);
        } while (remaining-- != 0);
        contactPool.Init(300, reinterpret_cast<SClsnContact *>(g_aClsnContacts));
    }
}

GAME_STARTUP("LARGEST_MOVE_PER_TICK");
