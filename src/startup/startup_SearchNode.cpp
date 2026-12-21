// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "AISplinePath.h"
#include "AIPathSearch.h"
#include "PlacementNew.h"
#include "SearchNodePool.h"

// The startup loop below supplies the constructors, one per slot.
static unsigned char s_rsnAreaAStarSearchNodePool[1228 * sizeof(CAreaSearchNode)]
    __attribute__((aligned(__alignof__(CAreaSearchNode))));
extern CAreaSearchNodePoolInit s_AStarSearchNodePoolInit;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        unsigned char *slot = s_rsnAreaAStarSearchNodePool;
        int remaining = 1227;
        do {
            new (slot) CAreaSearchNode;
            slot += sizeof(CAreaSearchNode);
        } while (remaining-- != 0);
        new (&s_AStarSearchNodePoolInit) CAreaSearchNodePoolInit(
            reinterpret_cast<CAreaSearchNode *>(s_rsnAreaAStarSearchNodePool), 1228);
        s_AStarSearchNodePoolInit.Init();
    }
}

GAME_STARTUP("__15CAreaSearchNode");
