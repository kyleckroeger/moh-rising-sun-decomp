// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include "Projector.h"
#include "ProjectorSystemDef.h"
#include "StartupStorage.h"

typedef _STL::map<unsigned int, CProjectorSystemDef> ProjectorDefMap;
static unsigned char g_ProjectorSystemsDefs[sizeof(ProjectorDefMap)]
    __attribute__((aligned(__alignof__(ProjectorDefMap))));

static inline void InitProjectors(int capacity) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    ProjectorList &list = g_ProjectorList;
    list.storage = 0;
    list.active = 0;
    list.free = 0;
    list.capacity = capacity;
    list.count = 0;
}

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        InitProjectors(0);
        new (StartupStorage(g_ProjectorSystemsDefs)) ProjectorDefMap;
    }
}
