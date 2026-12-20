// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include <vector>
#include "ContainerTypes.h"
#include <list>
#include "StartupStorage.h"

struct TriggerObject;
struct AStarVolume {
    unsigned char network;
    TriggerObject *trigger;
};
typedef _STL::map<unsigned char, PathFindingNetwork> NetworkMap;
typedef _STL::list<AStarVolume> VolumeList;

extern NetworkMap g_networks;
extern VolumeList g_astar_volumes;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_networks)) NetworkMap;
        new (StartupStorage(g_astar_volumes)) VolumeList;
    }
}

GAME_STARTUP("RegisterLinkTo__18PathFindingNetworkP13TriggerObjectiii");
