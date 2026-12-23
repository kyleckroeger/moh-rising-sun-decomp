// AI-assisted partial GR8E69 reconstruction. See docs/Behaviors.md.
#include "AIFloodSearch.h"
#include "AISplinePath.h"

void CFloodSearch::AddConnectedAreas(short area) {
    CAreaPathNode *node = AIPathFinding::GetPathNodeByIndex(area);
    for (int i = 0; i < node->linkCount; ++i) {
        const BPDLinkEdge &link = node->links[i];
        if (total < limit)
            AddArea(link.NodeIndex());
        else
            break;
    }
}
