// AI-assisted reconstruction from GR8E69. Views of the A* search and area path node
// classes; class and method names come from the symbol table, member names are inferred.
// See docs/Behaviors.md.
#ifndef GAME_AI_PATH_SEARCH_H
#define GAME_AI_PATH_SEARCH_H
#include "AITargeting.h"
#include "LinkedList.h"
class CAreaPathNode;
class CLine2;
class CAreaSearchNode : public CLinkedListElement {
  public:
    CAreaSearchNode();
    ~CAreaSearchNode();
    void *operator new(unsigned int, void *p) { return p; }
    static CAreaSearchNode *GetFreeNode();
    static void DeleteNode(CAreaSearchNode *);
    static void Reset();
    float GetHeuristicValue(const CVector3 &);
    float GetCostValue(const CAreaSearchNode *);
    CAreaSearchNode *GetNextNonOptimizedNode();
    CAreaSearchNode *Setup(CAreaSearchNode *, CAreaPathNode *, const CAreaPathNode *,
                           const CVector3 &, const CVector3 &, int);
    int DirectPathOk(const CLine2 &, CAreaSearchNode *);
    int DirectPathToSearchNodeOk(CAreaSearchNode *);
    int DirectPathToPositionOk(const CVector3 &, CAreaSearchNode *);
    void WalkDirect(CAreaSearchNode *, const CVector3 &);

    CAreaSearchNode *freeLink; // +0x04, parent during a search, free-list link when unused
    CAreaPathNode *pathNode;   // +0x08
    unsigned char unknown0c[2];
    unsigned short field0e;    // Used as an area index by CSplinePath.
    CVector3 position;         // +0x10
    float pathCost;           // +0x20
    float bestCost;            // +0x24; compared by GetBestPath.
    float priority;           // +0x28
    int open;                  // +0x2c
    int optimized;             // +0x30
    int jumpLink;             // +0x34, set on the parent when adding a jump
    unsigned char unknown38[0x40 - 0x38];
};
class CAreaSearchNodeQueue {
  public:
    void Insert(CAreaSearchNode *);
    void ReplaceElement(CAreaSearchNode *, CAreaSearchNode *);
    void ReplaceElement(int, CAreaSearchNode *);
    void RemoveElement(int);
    CAreaSearchNode *PopFirst();
    void Clear();

    // Heap indices start at 1. The first word is the next free index.
    union {
        int end;
        CAreaSearchNode *nodes[4096];
    };
};
typedef char AreaSearchQueueSize[sizeof(CAreaSearchNodeQueue) == 0x4000 ? 1 : -1];
#endif
