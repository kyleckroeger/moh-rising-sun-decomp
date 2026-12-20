// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include <string>
#include "StartupStorage.h"

namespace EALA { class EAGLLoader; }
typedef _STL::map<_STL::string, EALA::EAGLLoader *> FilenameMap;
typedef _STL::map<const void *, EALA::EAGLLoader *> PointerMap;

extern FilenameMap g_mapByFilename __asm__("_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa.g_mapByFilename");
extern PointerMap g_mapByPointer __asm__("_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa.g_mapByPointer");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_mapByFilename)) FilenameMap;
        new (StartupStorage(g_mapByPointer)) PointerMap;
    }
}

GAME_STARTUP("Shutdown__Q24EALA10EAGLLoader");
