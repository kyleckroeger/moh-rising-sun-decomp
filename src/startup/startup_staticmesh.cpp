// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include <vector>
#include "ContainerTypes.h"
#include "StartupStorage.h"

typedef _STL::map<StaticMesh *, _STL::vector<AnimShape> > ShapeMap;

extern ShapeMap g_animShapesMap;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_animShapesMap)) ShapeMap;
    }
}
