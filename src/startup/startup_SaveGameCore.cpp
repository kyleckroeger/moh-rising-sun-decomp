// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <list>
#include "StartupStorage.h"

class CSaveGamePopup;
typedef _STL::list<CSaveGamePopup *> PopupList;

extern PopupList g_listPopups;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_listPopups)) PopupList;
    }
}
