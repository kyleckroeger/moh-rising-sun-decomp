// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include <vector>
#include <string>
#include "StartupStorage.h"

struct FlexPropFormat;
struct FlexPropClassFormat;
typedef _STL::map<_STL::string, FlexPropClassFormat *> ClassMap;
typedef _STL::map<_STL::string, FlexPropFormat *> PropertyMap;
typedef _STL::vector<FlexPropFormat *> PropertyVector;

extern ClassMap g_classes;
extern PropertyMap g_properties_map;
extern PropertyVector g_properties;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_classes)) ClassMap;
        new (StartupStorage(g_properties_map)) PropertyMap;
        new (StartupStorage(g_properties)) PropertyVector;
    }
}

GAME_STARTUP("kCLASS_MATRIX_NAME");
