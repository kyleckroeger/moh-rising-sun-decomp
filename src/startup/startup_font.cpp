// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include <vector>
#include "ContainerTypes.h"
#include "StartupStorage.h"

typedef _STL::vector<CFont::FontRef> FontRefs;
extern FontRefs fontRefs __asm__("_5CFont.fontRefs");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(fontRefs)) FontRefs;
    }
}

GAME_STARTUP("__5CFont");
