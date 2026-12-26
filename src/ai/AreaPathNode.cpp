// AI-assisted reconstruction from GR8E69: the navigation mesh. Function and variable names come from the symbol
// table, member names are inferred. See docs/Behaviors.md and docs/Paths.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "CRC.h"
#include "AISplinePath.h"
#include "Endian.h"
#include "OffsetPtr.h"
#include "CLine2.h"
#include "WorldObject.h"
#include "IVolume.h"

PropVec3 *g_pAreaVertices = 0;
int g_iNumAreaVertices = 0;
CAreaPathNode *g_pPathFindingAreas = 0;
int g_iNumPathFindingAreas = 0;
static BPDPathFindingBSP *g_pPathFindingBSPs = 0;
static int g_iNumPathFindingBSP = 0;
CLine2 g_BorderLine;

BPDPathFindingBSPBranch *AIPathFinding::GetBSP(int network) {
    for (int i = 0; i < g_iNumPathFindingBSP; i++) {
        if (g_pPathFindingBSPs[i].network == network)
            return g_pPathFindingBSPs[i].branches;
    }
    return 0;
}

void AIPathFinding::ImportAreaPathNodeNetwork(BPDHeader *header) {
    offsetPtr(header->areas, (int)header);
    offsetPtr(header->points, (int)header);
    offsetPtr(header->bsp, (int)header);
    g_pAreaVertices = header->points;
    g_iNumAreaVertices = header->pointCount;
    g_pPathFindingAreas = (CAreaPathNode *)header->areas;
    g_iNumPathFindingAreas = header->areaCount;
    g_pPathFindingBSPs = header->bsp;
    g_iNumPathFindingBSP = header->bspCount;
    for (int v = 0; v < g_iNumAreaVertices; v++) {
        PropVec3 &point = g_pAreaVertices[v];
        ChangeEndian(point.x);
        ChangeEndian(point.y);
        ChangeEndian(point.z);
    }
    for (int a = 0; a < g_iNumPathFindingAreas; a++) {
        CAreaPathNode &area = g_pPathFindingAreas[a];
        ChangeEndian(area.links);
        ChangeEndian(area.vertexIndices);
        offsetPtr(area.vertexIndices, (int)header);
        offsetPtr(area.links, (int)header);
        int count = area.linkCount + area.borderVertexCount;
        for (int j = 0; j < count; j++)
            ChangeEndian(area.vertexIndices[j]);
        for (int k = 0; k < area.linkCount; k++)
            ChangeEndian(area.links[k].nodeAndType);
    }
    for (int b = 0; b < g_iNumPathFindingBSP; b++) {
        ChangeEndian(g_pPathFindingBSPs[b].branches);
        ChangeEndian(g_pPathFindingBSPs[b].branchCount);
        offsetPtr(g_pPathFindingBSPs[b].branches, (int)header);
        for (int j = 0; j < g_pPathFindingBSPs[b].branchCount; j++) {
            BPDPathFindingBSPBranch &branch = g_pPathFindingBSPs[b].branches[j];
            ChangeEndian(branch.back);
            ChangeEndian(branch.front);
            ChangeEndian(branch.a);
            ChangeEndian(branch.b);
            ChangeEndian(branch.c);
            ChangeEndian(branch.d);
        }
    }
}

CAreaPathNode *AIPathFinding::GetClosestPathNode(const CVector3 &point, int network) {
    if (!g_pPathFindingAreas)
        return 0;
    if (network < 0)
        network = CAIAreaPathFinding::WhichNetwork(point);
    int index = AreaPathBSP::GetCurrentNode(point, network);
    if (index < 0 || index > g_iNumPathFindingAreas)
        return 0;
    return &g_pPathFindingAreas[index];
}

namespace AIPathFinding {
static int g_iLastPathNodeUpdatedOutOfArea = 0;
}

CAreaPathNode *AIPathFinding::GetPathNodeByIndex(unsigned short index) { return &g_pPathFindingAreas[index]; }
unsigned short AIPathFinding::GetIndexByPathNode(CAreaPathNode *node) { return node - g_pPathFindingAreas; }

bool AIPathFinding::IsPointOnNetwork(const CVector3 &point) {
    CAreaPathNode *node = GetClosestPathNode(point, -1);
    if (node)
        return node->ContainsPoint(point);
    return false;
}

void AIPathFinding::UpdateAStarNodesOutOfArea() {
    if (g_iNumPathFindingAreas) {
        for (int i = 0; i < 50; i++) {
            g_iLastPathNodeUpdatedOutOfArea = (g_iLastPathNodeUpdatedOutOfArea + 1) % g_iNumPathFindingAreas;
            g_pPathFindingAreas[g_iLastPathNodeUpdatedOutOfArea].UpdateOutOfArea();
        }
    }
}

void AIPathFinding::ResetAreaPathNodes() {
    g_iLastPathNodeUpdatedOutOfArea = 0;
    for (int i = 0; i < g_iNumPathFindingAreas; i++)
        g_pPathFindingAreas[i].ResetOutOfArea();
}

extern "C" float sqrtf(float);

float CAreaPathNode::GetClosestPosition(const CVector3 &point, CVector3 &out) const {
    float best = 0.0f;
    const PropVec3 *closest = 0;
    int count = linkCount + borderVertexCount;
    for (int i = 0; i < count; i++) {
        const PropVec3 &a = g_pAreaVertices[vertexIndices[i]];
        CVector3 v(a.x, a.y, a.z);
        float distance = v.DistanceSquaredXY(point);
        if (!closest || !(distance >= best)) {
            best = distance;
            closest = &g_pAreaVertices[vertexIndices[i]];
        }
    }
    out.Set(closest->x, closest->y, closest->z);
    return sqrtf(best);
}

bool CAreaPathNode::ContainsPoint(const CVector3 &point) const {
    int side = 0, sideSet = 0;
    int count = linkCount + borderVertexCount;
    for (int i = 0; i < count; i++) {
        const PropVec3 &a = g_pAreaVertices[vertexIndices[i]];
        const PropVec3 &b = g_pAreaVertices[vertexIndices[(i + 1) % count]];
        float cross = (point.y - a.y) * (b.x - a.x) - (point.x - a.x) * (b.y - a.y);
        if (__builtin_fabsf(cross) < 0.1f)
            continue;
        int positive = cross >= 0.0f;
        if (sideSet) {
            if (side != positive)
                return false;
        } else {
            side = positive;
            sideSet = 1;
        }
    }
    return true;
}

bool CAreaPathNode::GetEdgeVertices(CAreaPathNode *other, CVector3 &a, CVector3 &b) const {
    int index = AIPathFinding::GetIndexByPathNode(other);
    for (int i = 0; i < linkCount; i++) {
        if (index == links[i].NodeIndex()) {
            PropVec3 v = g_pAreaVertices[vertexIndices[links[i].vertex0]];
            a.Set(v.x, v.y, v.z);
            v = g_pAreaVertices[vertexIndices[links[i].vertex1]];
            b.Set(v.x, v.y, v.z);
            return true;
        }
    }
    return false;
}

// Stand-in. Proven: the original's constant pool has a 0.0f and a 1.0f here, and no surviving function uses them, so the
// linker removed one. Building a flat vector needs exactly these. Guessed: the name and the test.
bool CAreaPathNode::ContainsPoint(const CVector2 &point) const {
    CVector3 flat(point.x, point.y, 0.0f);
    return ContainsPoint(flat);
}

bool CAreaPathNode::LineIntersectsBorderEdges(const CLine2 &line, CVector2 *hit) const {
    int linkIndex = 0;
    int count = linkCount + borderVertexCount;
    for (int i = 0; i < count; i++) {
        if (linkIndex < linkCount && links[linkIndex].vertex0 == i) {
            linkIndex++;
            continue;
        }
        CVector2 a, b;
        a.Set(g_pAreaVertices[vertexIndices[i]].x, g_pAreaVertices[vertexIndices[i]].y);
        b.Set(g_pAreaVertices[vertexIndices[(i + 1) % count]].x, g_pAreaVertices[vertexIndices[(i + 1) % count]].y);
        CLine2 edge(a, b);
        g_BorderLine = edge;
        if (line.Intersect(g_BorderLine, 0.01f, hit))
            return true;
    }
    return false;
}

CAreaPathNode *CAreaPathNode::LineIntersectsLinkEdges(const CLine2 &line, CVector2 *hit, CAreaPathNode *except) const {
    for (int i = 0; i < linkCount; i++) {
        CVector2 a, b;
        a.Set(g_pAreaVertices[vertexIndices[links[i].vertex0]].x, g_pAreaVertices[vertexIndices[links[i].vertex0]].y);
        b.Set(g_pAreaVertices[vertexIndices[links[i].vertex1]].x, g_pAreaVertices[vertexIndices[links[i].vertex1]].y);
        CLine2 edge(a, b);
        if (line.Intersect(edge, 0.000001f, hit)) {
            CAreaPathNode *node = AIPathFinding::GetPathNodeByIndex(links[i].NodeIndex());
            if (!except || node != except)
                return node;
        }
    }
    return 0;
}

bool CAreaPathNode::LineEndsAtLinkEdge(const CLine2 &line, CAreaPathNode *neighbor) const {
    float distanceSquared;
    for (int i = 0; i < linkCount; ++i) {
        if (AIPathFinding::GetPathNodeByIndex(links[i].NodeIndex()) != neighbor)
            continue;
        CVector2 a;
        a.Set(g_pAreaVertices[vertexIndices[links[i].vertex0]].x, g_pAreaVertices[vertexIndices[links[i].vertex0]].y);
        CVector2 delta = a;
        delta -= line.end;
        distanceSquared = delta.LengthSquared();
        if (distanceSquared < 0.000001f)
            return true;
        CVector2 b;
        b.Set(g_pAreaVertices[vertexIndices[links[i].vertex1]].x, g_pAreaVertices[vertexIndices[links[i].vertex1]].y);
        delta = b;
        delta -= line.end;
        distanceSquared = delta.LengthSquared();
        if (distanceSquared >= 0.000001f)
            break;
        return true;
    }
    return false;
}

bool CAreaPathNode::GetClosestPointOnBorder(const CVector3 &point, CVector3 &out) const {
    if (ContainsPoint(point)) {
        out = point;
        return false;
    }
    float best = 10000000.0f;
    int found = 0;
    CVector2 closest;
    int count = linkCount + borderVertexCount;
    for (int i = 0; i < count; i++) {
        CVector2 a, b;
        a.Set(g_pAreaVertices[vertexIndices[i]].x, g_pAreaVertices[vertexIndices[i]].y);
        b.Set(g_pAreaVertices[vertexIndices[(i + 1) % count]].x, g_pAreaVertices[vertexIndices[(i + 1) % count]].y);
        CLine2 edge(a, b);
        CVector2 p, hit;
        p.Set(point.x, point.y);
        float distance = edge.GetClosestPointSquared(p, &hit);
        if (distance < best || !found) {
            best = distance;
            closest = hit;
            found = 1;
        }
    }
    out.Set(closest.x, closest.y, point.z);
    return true;
}

float CAreaPathNode::GetFurthestVertex(const CVector3 &from, const CVector3 &to, CVector3 *out, bool nearTo) const {
    float best = -1.0f;
    int count = linkCount + borderVertexCount;
    for (int i = 0; i < count; i++) {
        CVector3 v(g_pAreaVertices[vertexIndices[i]].x, g_pAreaVertices[vertexIndices[i]].y, 0.0f);
        float toDistance = v.DistanceSquared(to);
        float fromDistance = v.DistanceSquared(from);
        if (!nearTo) {
            if (toDistance < fromDistance)
                continue;
        }
        if (toDistance > best || !(best >= 0.0f)) {
            if (out)
                *out = v;
            best = toDistance;
        }
    }
    return best;
}

bool CAreaPathNode::IsEdgeConnected(int vertex) const {
    for (int i = 0; i < linkCount; i++) {
        if (links[i].vertex0 == vertex)
            return true;
    }
    return false;
}

int AreaPathBSP::GetCurrentNode(const CVector3 &point, int network) {
    BPDPathFindingBSPBranch *planes = AIPathFinding::GetBSP(network);
    if (!planes)
        return -1;
    int node = 0;
    do {
        if (!(planes[node].a * point.x + planes[node].b * point.y + planes[node].c * point.z + planes[node].d <= 0.0f))
            node = planes[node].front;
        else
            node = planes[node].back;
    } while (node > 0);
    return ~node;
}

CVector3 CAreaPathNode::GetCentroid() const {
    CVector3 sum;
    sum.Zero();
    int count = borderVertexCount + linkCount;
    if (count <= 2)
        return sum;
    for (int i = 0; i < count; i++) {
        CVector3 v;
        v.Set(g_pAreaVertices[vertexIndices[i]].x, g_pAreaVertices[vertexIndices[i]].y, g_pAreaVertices[vertexIndices[i]].z);
        sum += v;
    }
    sum *= 1.0f / count;
    return sum;
}

void CAreaPathNode::BiasTowardCentroid(CVector3 *point, float distance) const {
    const CVector3 &centroid = GetCentroid();
    CVector3 d;
    d.Set(centroid.x - point->x, centroid.y - point->y, centroid.z - point->z);
    if (!(sqrtf(d.LengthSquared()) >= distance)) {
        *point = centroid;
    } else {
        float length = sqrtf(d.LengthSquared());
        if (length != 0.0f)
            d *= 1.0f / length;
        d *= distance;
        *point += d;
    }
}

float CAreaPathNode::GetClosestPointSquared(const CVector3 &point, CVector3 *out) const {
    CVector3 closest;
    float best = 1000000000.0f;
    int count = borderVertexCount + linkCount;
    for (int i = 0; i < count; i++) {
        CVector2 a, b, p, hit;
        int index = vertexIndices[i];
        int next = vertexIndices[(i + 1) % count];
        a.Set(g_pAreaVertices[index].x, g_pAreaVertices[index].y);
        b.Set(g_pAreaVertices[next].x, g_pAreaVertices[next].y);
        CLine2 edge(a, b);
        p.Set(point.x, point.y);
        float distance = edge.GetClosestPointSquared(p, &hit);
        if (!(distance >= best)) {
            best = distance;
            closest.Set(hit.x, hit.y, g_pAreaVertices[index].z);
        }
    }
    if (out) {
        CVector3 toCentroid = GetCentroid();
        toCentroid -= closest;
        float length = sqrtf(toCentroid.LengthSquared());
        if (length != 0.0f)
            toCentroid *= 1.0f / length;
        toCentroid *= 0.01f;
        closest += toCentroid;
        *out = closest;
    }
    return best;
}

CAreaPathNode *CAreaPathNode::GetCloserLink(const CVector3 &point) const {
    CAreaPathNode *best = 0;
    float bestDistance = GetClosestPointSquared(point, 0);
    for (int i = 0; i < linkCount; i++) {
        CAreaPathNode *node = AIPathFinding::GetPathNodeByIndex(links[i].NodeIndex());
        float distance = node->GetClosestPointSquared(point, 0);
        if (!(distance >= bestDistance)) {
            bestDistance = distance;
            best = node;
        }
    }
    return best;
}

void CAreaPathNode::UpdateOutOfArea() {
    CVector3 low, high;
    int count = borderVertexCount + linkCount;
    for (int i = 0; i < count; ++i) {
        float x = g_pAreaVertices[vertexIndices[i]].x;
        float y = g_pAreaVertices[vertexIndices[i]].y;
        int inside = 0;
        CWorldObject::CompartmentList::iterator it(0);
        for (it = g_scene.world->compartments.begin(); it != g_scene.world->compartments.end(); it++) {
            ISceneNode *compartment = (ISceneNode *)*it;
            IVolume *volume = (IVolume *)compartment->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
            volume->GetExtents(low, high);
            if (!(x < low.x || x > high.x || y < low.y) && y <= high.y) {
                inside = 1;
                break;
            }
        }
        if (!inside) {
            MarkAsOutOfArea();
            return;
        }
    }
    MarkAsInArea();
}

void CAreaPathNode::ResetOutOfArea() { MarkAsInArea(); }
void CAreaPathNode::MarkAsOutOfArea() { inArea = 0; }
void CAreaPathNode::MarkAsInArea() { inArea = 1; }

static inline void SetEdge(CLine2 &edge, const CVector2 &a, const CVector2 &b) {
    edge.start = a;
    edge.end = b;
}

static inline int LinkType(const BPDLinkEdge &link) { return link.nodeAndType >> 14; }

int CAreaPathNode::GetNextNode(CLine2 &line, int previous) const {
    for (int i = 0; i < linkCount; ++i) {
        // The executable compares the two-bit type to 4, outside its range.
        short type = LinkType(links[i]);
        bool skip = type == 4;
        if (skip)
            continue;

        short index = links[i].NodeIndex();
        bool previousNode = index == previous;
        if (previousNode)
            continue;

        CLine2 edge;
        CVector2 a, b;
        const BPDLinkEdge &link = links[i];

        int indexA = vertexIndices[link.vertex0];
        float ya = g_pAreaVertices[indexA].y;
        float &outAY = a.y;
        float xa = g_pAreaVertices[indexA].x;
        a.x = xa;
        outAY = ya;

        int indexB = vertexIndices[link.vertex1];
        float yb = g_pAreaVertices[indexB].y;
        float &outBY = b.y;
        float xb = g_pAreaVertices[indexB].x;
        b.x = xb;
        outBY = yb;

        SetEdge(edge, a, b);
        CVector2 hit;
        bool misses = !line.Intersect(edge, 0.01f, &hit);
        if (misses)
            continue;
        short next = links[i].NodeIndex();
        return next;
    }
    return -1;
}

// Stand-in. Proven: the original's constant pool has 1000000000.0f and 1.0f here, and no surviving function uses them, so
// the linker removed one. GetClosestPointSquared starts its search from the same large value. Guessed: the rest.
CAreaPathNode *CAreaPathNode::GetClosestLink(const CVector3 &point) const {
    CAreaPathNode *best = 0;
    float bestDistance = 1000000000.0f;
    for (int i = 0; i < linkCount; i++) {
        CAreaPathNode *node = AIPathFinding::GetPathNodeByIndex(links[i].NodeIndex());
        CVector3 closest;
        float distance = node->GetClosestPointSquared(point, &closest);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = node;
        }
    }
    return best;
}

bool DirectPath(CAreaPathNode *node, CLine2 &line) {
    if (!node)
        return false;
    int previous = -1;
    CVector3 end(line.end.x, line.end.y, 0.0f);
    for (;;) {
        if (node->ContainsPoint(end))
            return true;
        int next = node->GetNextNode(line, previous);
        if (next == -1)
            return false;
        previous = AIPathFinding::GetIndexByPathNode(node);
        node = AIPathFinding::GetPathNodeByIndex(next);
    }
}

bool ClipLineToBorderEdge(CAreaPathNode *node, CVector3 &from, CVector3 &to, CAreaPathNode **outNode) {
    if (node) {
        CVector2 a, b, hit;
        a.Set(from.x, from.y);
        b.Set(to.x, to.y);
        CLine2 line(a, b);
        if (a.x == b.x && a.y == b.y)
            return false;
        CAreaPathNode *previous = 0;
        int tries = 49;
        do {
            if (node->ContainsPoint(to)) {
                *outNode = node;
                return false;
            }
            CAreaPathNode *next = node->LineIntersectsLinkEdges(line, &hit, previous);
            if (!next) {
                if (node->LineIntersectsBorderEdges(line, &hit)) {
                    to.x = hit.x;
                    to.y = hit.y;
                } else {
                    to.x = from.x;
                    to.y = from.y;
                }
                *outNode = node;
                return true;
            }
            previous = node;
            node = next;
        } while (--tries);
    }
    return false;
}
