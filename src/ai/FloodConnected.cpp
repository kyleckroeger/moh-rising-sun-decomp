// AI-assisted partial GR8E69 reconstruction. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIFloodSearch.h"
#include "AISplinePath.h"

void CFloodSearch::AddConnectedAreas(short area) {
    CAreaPathNode *node = AIPathFinding::GetPathNodeByIndex(area);
    for (int i = 0; ; ++i) {
        if (i >= node->linkCount || total >= limit) return;
        AddArea(node->links[i].NodeIndex());
    }
}
#endif
