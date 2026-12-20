// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include "StartupStorage.h"

struct TriggerObject;
struct MMGBidInfo;
struct BSObject;
class CStaticObject;
typedef _STL::map<TriggerObject *, MMGBidInfo *> BidInfoMap;
typedef _STL::map<int, BSObject *> FeederMap;
typedef _STL::map<int, CStaticObject *> GunMap;

extern BidInfoMap g_MMGBidInfoMap;
extern FeederMap g_MMGFeederMap;
extern GunMap g_guns;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_MMGBidInfoMap)) BidInfoMap;
        new (StartupStorage(g_MMGFeederMap)) FeederMap;
        new (StartupStorage(g_guns)) GunMap;
    }
}
