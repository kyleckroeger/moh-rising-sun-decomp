// AI-assisted reconstruction from GR8E69: a breadth-first flood through the area path nodes around a start area.
// Class and method names come from the symbol table; member names are inferred from this code. See docs/Behaviors.md.
#include "AIFloodSearch.h"
#include "AISplinePath.h"

static inline bool HasBit(unsigned int word, unsigned int bit) { return (word & bit) != 0; }

void CFloodSearch::AddArea(short area) {
    unsigned int word = area >> 5;
    unsigned int bit = 1 << (area & 31);
    if (!HasBit(visited[word], bit)) {
        list[tail++] = area;
        visited[word] |= bit;
        total++;
        pending++;
    }
}

short CFloodSearch::RemoveArea() {
    pending--;
    return list[head++];
}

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

void CFloodSearch::ExpandList() {
    int end = tail;
    for (int i = expanded; i < end; i++)
        AddConnectedAreas(list[i]);
    expanded = head;
}

void CFloodSearch::BeginSearch(short area, float radius) {
    head = 0;
    tail = 0;
    expanded = 0;
    for (int i = 15; i >= 0; i--)
        visited[i] = 0;
    radiusSquared = radius * radius;
    limit = 32;
    pending = 0;
    total = 0;
    AddArea(area);
}

int CFloodSearch::GetNextArea(short &area) {
    if (head == tail)
        ExpandList();
    if (head != tail) {
        area = RemoveArea();
        return 1;
    }
    return 0;
}
