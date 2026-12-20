// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "AISplinePath.h"
#include "AIPathSearch.h"
#include "PlacementNew.h"

class CAreaSearchNodePoolInit {
  public:
    CAreaSearchNodePoolInit(CAreaSearchNode *p, int n) : pool(p), count(n) {}
    void Init();
    CAreaSearchNode *pool;
    int count;
};

extern CAreaSearchNode s_rsnAreaAStarSearchNodePool[1228];
extern CAreaSearchNodePoolInit s_AStarSearchNodePoolInit;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        CAreaSearchNode *node = s_rsnAreaAStarSearchNodePool;
        int remaining = 1227;
        do {
            new (node++) CAreaSearchNode;
        } while (remaining-- != 0);
        new (&s_AStarSearchNodePoolInit) CAreaSearchNodePoolInit(s_rsnAreaAStarSearchNodePool, 1228);
        s_AStarSearchNodePoolInit.Init();
    }
}

GAME_STARTUP("__15CAreaSearchNode");
