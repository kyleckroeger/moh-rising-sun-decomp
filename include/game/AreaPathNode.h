// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
// The navigation mesh: area nodes, their links and the BSP that finds them.
#ifndef GAME_AREA_PATH_NODE_H
#define GAME_AREA_PATH_NODE_H
#include "BPD.h"
#include "CLine2.h"
#include "CVector3.h"

// One link from an area node to a neighbor (four bytes, from the stride of the link walks).
struct BPDLinkEdge {
    unsigned short nodeAndType; // The low 14 bits are the neighbor's node index.
    unsigned char vertex0;      // +0x02; index into the owner's vertex indices.
    unsigned char vertex1;      // +0x03
    int NodeIndex() const { return nodeAndType & 0x3fff; }
};
// One splitting plane of an area BSP (24 bytes, from the stride).
struct BPDPathFindingBSPBranch {
    float a, b, c, d;
    int front; // +0x10
    int back;  // +0x14
};
// One BSP per network (twelve bytes, from the stride).
struct BPDPathFindingBSP {
    BPDPathFindingBSPBranch *branches;
    int branchCount;
    unsigned char network; // +0x08
};
extern PropVec3 *g_pAreaVertices;
// A* area node. Sixteen bytes; the member names are inferred from the geometry functions.
class CAreaPathNode {
  public:
    float GetFurthestVertex(const CVector3 &, const CVector3 &, CVector3 *, bool) const;
    void BiasTowardCentroid(CVector3 *, float) const;
    bool ContainsPoint(const CVector3 &) const;
#ifdef GAME_WHOLE_FILE
    bool ContainsPoint(const CVector2 &) const;                // Stand-in; see AreaPathNode.cpp.
    CAreaPathNode *GetClosestLink(const CVector3 &) const; // Stand-in; see AreaPathNode.cpp.
#endif
    void UpdateOutOfArea();
    void ResetOutOfArea();
    void MarkAsOutOfArea();
    void MarkAsInArea();
    bool GetEdgeVertices(CAreaPathNode *, CVector3 &, CVector3 &) const;
    bool IsEdgeConnected(int) const;
    CAreaPathNode *GetCloserLink(const CVector3 &) const;
    CVector3 GetCentroid() const;
    float GetClosestPointSquared(const CVector3 &, CVector3 *) const;
    float GetClosestPosition(const CVector3 &, CVector3 &) const;
    CAreaPathNode *LineIntersectsLinkEdges(const CLine2 &, CVector2 *, CAreaPathNode *) const;
    int GetNextNode(CLine2 &, int) const;
    bool LineEndsAtLinkEdge(const CLine2 &, CAreaPathNode *) const;
    bool GetClosestPointOnBorder(const CVector3 &, CVector3 &) const;
    bool LineIntersectsBorderEdges(const CLine2 &, CVector2 *) const;
    class CAreaSearchNode *searchNode; // +0x00
    unsigned char borderVertexCount; // +0x04
    unsigned char linkCount;         // +0x05
    unsigned char inArea;            // +0x06
    unsigned char network;           // +0x07
    unsigned short *vertexIndices;   // +0x08; borderVertexCount + linkCount entries.
    BPDLinkEdge *links;                // +0x0c
};

// Static navigation-mesh query. A namespace, not a class: ProDG mangles a no-argument
// function in a namespace with a trailing `v` (`ResetAreaPathNodes__13AIPathFindingv`) and a
// no-argument class static without one (`f__1A`), and `_13AIPathFinding.g_iLastPathNodeUpdatedOutOfArea`
// has local binding, which a class static data member cannot have.
namespace AIPathFinding {
    void ResetAreaPathNodes();
    BPDPathFindingBSPBranch *GetBSP(int);
    void ImportAreaPathNodeNetwork(BPDHeader *);
    CAreaPathNode *GetClosestPathNode(const CVector3 &, int);
    CAreaPathNode *GetPathNodeByIndex(unsigned short);
    unsigned short GetIndexByPathNode(CAreaPathNode *);
    bool IsPointOnNetwork(const CVector3 &);
    void UpdateAStarNodesOutOfArea();
}
namespace AreaPathBSP {
    int GetCurrentNode(const CVector3 &, int);
}
extern CLine2 g_BorderLine;
extern CAreaPathNode *g_pPathFindingAreas;
extern int g_iNumPathFindingAreas;
extern int g_iNumAreaVertices;

#endif
