// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include <string>

namespace EALA { namespace Character { class SkeletonData; } }
#include "StartupStorage.h"

typedef _STL::map<_STL::string, EALA::Character::SkeletonData *> SkeletonMap;

extern SkeletonMap g_mapData __asm__("_50_GLOBAL_.N.source_Character_SkeletonData.cppoRaaaa.g_mapData");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_mapData)) SkeletonMap;
    }
}

GAME_STARTUP("__Q34EALA9Character12SkeletonDataPCc");
