// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include <string>
#include "EALAResource.h"
#include "StartupStorage.h"

namespace EALA { namespace Character { class State; } }
// No comparator call occurs here. The original State map instantiations
// identify StringCompare and the reference-counted state value.
struct StringCompare : _STL::binary_function<_STL::string, _STL::string, bool> {
    bool operator()(const _STL::string &, const _STL::string &) const;
};
typedef _STL::map<_STL::string, EALA::Resource::Pointer<EALA::Character::State>, StringCompare> StateMap;
extern StateMap g_mapStates;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_mapStates)) StateMap;
    }
}

GAME_STARTUP("__Q34EALA9Character5State");
