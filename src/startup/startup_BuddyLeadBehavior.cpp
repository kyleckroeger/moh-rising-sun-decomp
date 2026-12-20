// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include <map>
#include "StartupStorage.h"

struct Checkpoint_t;
typedef _STL::map<int, Checkpoint_t *> CheckpointMap;

extern CheckpointMap g_checkpointMap;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_checkpointMap)) CheckpointMap;
    }
}
