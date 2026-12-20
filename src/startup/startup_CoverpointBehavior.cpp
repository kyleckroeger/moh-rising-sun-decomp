// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <list>
#include "StartupStorage.h"

class CCoverPoint;
typedef _STL::list<CCoverPoint *> CoverPointList;

extern CoverPointList g_Coverpoints;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_Coverpoints)) CoverPointList;
    }
}
