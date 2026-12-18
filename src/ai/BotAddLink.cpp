// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"

static inline void SetType(BPDLinkEdge *edge, unsigned short type) {
    edge->nodeAndType = (type << 14) | (edge->nodeAndType & 0x3fff);
}

static int nLink = 0;
static int nLinksAdded = 0;
static BPDLinkEdge LinkData[256];

void AddLink(CAreaPathNode *area, int edge, CAreaPathNode *other, int type) {
    if (!nLinksAdded) {
        BPDLinkEdge *base = &LinkData[nLink];
        for (int i = 0; i < area->linkCount; ++i)
            LinkData[nLink++] = area->links[i];
        area->links = base;
    }
    BPDLinkEdge *link = &LinkData[nLink++];
    ++nLinksAdded;
    SetType(link, type);
    link->nodeAndType = (link->nodeAndType & 0xc000) | (AIPathFinding::GetIndexByPathNode(other) & 0x3fff);
    int count = area->linkCount + area->borderVertexCount;
    link->vertex0 = edge;
    link->vertex1 = (edge + 1) % count;
    ++area->linkCount;
    --area->borderVertexCount;
}
