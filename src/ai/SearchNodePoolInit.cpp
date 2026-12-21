// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "AISplinePath.h"
#include "AIPathSearch.h"
#include "SearchNodePool.h"

extern CAreaSearchNode *s_rsnAreaAStarSearchNodeFreeList;

void CAreaSearchNodePoolInit::Init() {
    CAreaSearchNode *list = 0;
    for (int i = 0; i < count; ++i) {
        pool[i].freeLink = list;
        pool[i].pathNode = 0;
        pool[i].open = 0;
        list = &pool[i];
    }
    s_rsnAreaAStarSearchNodeFreeList = list;
}
