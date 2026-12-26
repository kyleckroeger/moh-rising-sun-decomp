// AI-assisted reconstruction from GR8E69. the multiplayer bots' view of the path areas: cover edges,
// jump links, stealth looks and threat points. The original path is source/BOT/BotArea.cpp; function and variable names come from the symbol table, member names are inferred.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "BotArea.h"
#include "BotEdgeGeometry.h"
#include "TriggerObject.h"
#include <string.h>
#include "AIFilterGlobal.h"
#include "AIBot.h"
#include "SceneNode.h"
#include "AIFloodSearch.h"
#include "LevelAllocationScope.h"

extern "C" {
void *DWI_alloc(const char *, int, int);
int DWI_free(void *);
float sqrtf(float);
}
void DebugMsg(const char *, ...);
int IsPointVisible(const CVector3 &, const CVector3 &);
int FindContainingArea(CVector3 &);
int TeammateUsingCoverPoint(int, CBotObject *);
float GetHeightDiff(CVector3 &, CVector3 &, CVector3 &, CVector3 &);
void AddLink(CAreaPathNode *, int, CAreaPathNode *, int);
void SetJumpConnections2(float, CAreaPathNode *, CAreaPathNode *, int);
void FindMatchingXYEdge(CAreaPathNode *, int);
void SetJumpLinks(JumpData *);
void InitJumpPoints();
void SetupAreaEdge(CAreaPathNode *, int, int);
void CalcCheckEdges(CAreaEdge *);
void CalculateOpenRatio(CAreaPathNode *);

extern int g_bTeamDM;
extern int g_NumBotsCreated;

static float s_unknown2550 = 0.5f; // No surviving function uses it.
static CBotArea *s_BotAreas = 0;
static CAreaEdge *s_AreaEdges = 0;
static int bLookBehind = 0;
static JumpData s_JumpData[32];
static sCoverData s_CoverData;
static signed char s_JumpPtID[32];
static int s_nJumpPoints;
CFloodSearch g_FSearch;
static BPDLinkEdge LinkData[256];
static int s_nVisChecks;

void InitBotAreaData() {
    LevelAllocationScope scope("InitBotAreaData");
    int size = g_iNumPathFindingAreas * sizeof(CBotArea);
    if (!s_BotAreas)
        s_BotAreas = (CBotArea *)DWI_alloc("source/BOT/BotArea.cpp:49", size, 1024);
    size = g_iNumAreaVertices * sizeof(CAreaEdge);
    if (!s_AreaEdges)
        s_AreaEdges = (CAreaEdge *)DWI_alloc("source/BOT/BotArea.cpp:55", size, 1024);
}

void CleanBotAreaData() {
    if (s_BotAreas) {
        DWI_free(s_BotAreas);
        s_BotAreas = 0;
    }
    if (s_AreaEdges) {
        DWI_free(s_AreaEdges);
        s_AreaEdges = 0;
    }
}

CBotArea *GetBotArea(short index) { return &s_BotAreas[index]; }
CBotArea *GetBotArea(CAreaPathNode *node) { return &s_BotAreas[AIPathFinding::GetIndexByPathNode(node)]; }
CAreaEdge *GetAreaEdge(int index) { return &s_AreaEdges[index]; }

CAreaEdge *GetCoverEdge(int index) {
    CAreaEdge *edge = &s_AreaEdges[index];
    if (edge->coverData && s_AreaEdges[index].coverPoints > 0)
        return edge;
    return 0;
}

CAreaEdge *GetCoverEdge(int index, int vertex) {
    CAreaEdge *edge = &s_AreaEdges[index];
    if (edge->vertex1 == vertex && edge->coverData && s_AreaEdges[index].coverPoints > 0)
        return edge;
    return 0;
}

void CAreaEdge::GetEdgePoints(CVector3 &a, CVector3 &b) {
    a.Set(g_pAreaVertices[vertex0].x, g_pAreaVertices[vertex0].y, g_pAreaVertices[vertex0].z);
    b.Set(g_pAreaVertices[vertex1].x, g_pAreaVertices[vertex1].y, g_pAreaVertices[vertex1].z);
}

void CAreaEdge::GetEdgeVector(CVector3 &out) {
    CVector3 a, b;
    Point(a, vertex0);
    Point(b, vertex1);
    Subtract(out, b, a);
}

void CAreaEdge::GetMidPoint(CVector3 &out) {
    CVector3 a, b, delta;
    Point(a, vertex0);
    Point(b, vertex1);
    Subtract(delta, b, a);
    delta *= 0.5f;
    Add(out, a, delta);
}

static inline void Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

// Stand-ins: the RemovedFunctions in this file. Proven: the original's constant pool holds their constants at these places
// and its data their static values, and no surviving function uses them. A function never repeats a constant, so each
// repetition starts another function. The names, the bodies and the split between the functions are guessed.
static bool RemovedFunction1(float x) { return x == 1.0f || x == 0.0f || x == s_unknown2550; }

float InsideShadow2(CVector3 &point, CVector3 &start, CVector3 &edge) {
    CVector3 delta;
    Subtract(delta, point, start);
    CVector3 normal, temp;
    Cross(temp, delta, edge);
    normal.Set(temp.x, temp.y, temp.z);
    return normal.z;
}

static bool RemovedFunction2(float x) {
    return x == 1.0f || x == 0.0f || x == 0.5f || x == 0.707f || x == -0.707f;
}

static float RemovedFunction3(float x) {
    static float unknown2560[3] = { 1.0f, 0.866f, 1.5f };
    return x == 1.0f || x == 0.0f || x == 0.707f || x == -0.707f ? unknown2560[0] : unknown2560[1];
}

int FindAdjacentEdge(int vertex, int excluded, CVector3 &start, CVector3 &end) {
    for (int i = 0; i < g_iNumPathFindingAreas; ++i) {
        CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(i);
        int count = area->linkCount + area->borderVertexCount;
        for (unsigned char j = 0; j < count; ++j) {
            if (area->IsEdgeConnected(j))
                continue;
            int a = area->vertexIndices[j];
            int b = area->vertexIndices[(j + 1) % count];
            if ((a == vertex && b != excluded) || (b == vertex && a != excluded)) {
                int old = a;
                if (b == vertex) {
                    a = b;
                    b = old;
                }
                start.Set(g_pAreaVertices[a].x, g_pAreaVertices[a].y, g_pAreaVertices[a].z);
                end.Set(g_pAreaVertices[b].x, g_pAreaVertices[b].y, g_pAreaVertices[b].z);
                // Return the original first index even if the endpoints were swapped.
                return old;
            }
        }
    }
    return -1;
}

static inline void Extend(CVector3 &out, const CVector3 &origin, const CVector3 &direction, float distance) {
    out.x = direction.x * distance;
    out.y = direction.y * distance;
    out.z = direction.z * distance;
    out += origin;
}

int StealthLook2(short index, const CVector3 &direction, const CVector3 &origin, CVector3 &out) {
    static float look_ahead = 4.0f;
    CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(index);
    CVector3 forward(direction);
    int found = 0;
    int count = area->linkCount + area->borderVertexCount;
    for (unsigned char i = 0; i < count; ++i) {
        int first = area->vertexIndices[i];
        int second = area->vertexIndices[(i + 1) % count];
        CAreaEdge *edge = GetCoverEdge(first);
        if (!edge || edge->vertex1 != second)
            continue;
        CVector3 a, b;
        Point(a, first);
        Point(b, second);
        for (int side = 0; side < 2; ++side) {
            if (!edge->checkEndpoint[side])
                continue;
            CVector3 tangent;
            int crosses = 0;
            if (!edge->adjacent[side])
                continue;
            edge->adjacent[side]->GetEdgeVector(tangent);
            if (!side) {
                tangent.x = -tangent.x;
                tangent.y = -tangent.y;
                tangent.z = -tangent.z;
            }
            CVector3 ahead, behind;
            Extend(ahead, origin, direction, look_ahead);
            Extend(behind, origin, direction, -look_ahead);
            if (!side) {
                crosses = 0;
                if (!(InsideShadow2(behind, a, tangent) >= 0.0f))
                    crosses = InsideShadow2(ahead, a, tangent) > 0.0f;
            } else {
                if (!(InsideShadow2(behind, b, tangent) <= 0.0f))
                    crosses = InsideShadow2(ahead, b, tangent) < 0.0f;
            }
            if (crosses) {
                float length = sqrtf(tangent.LengthSquared());
                if (length != 0.0f)
                    tangent *= 1.0f / length;
                out = tangent;
                found = 1;
                const CVector3 &view = forward;
                float facing = view.x * tangent.x + view.y * tangent.y;
                int accept = 0;
                if (bLookBehind)
                    accept = facing < 0.707f;
                else if (!(facing >= 0.707f))
                    accept = facing > -0.707f;
                if (accept)
                    return 1;
            }
        }
    }
    return found;
}

static bool RemovedFunction4(float x) {
    return x == 1.0f || x == 10000000.0f || x == 25.0f || x == 0.0f || x == 1.5f;
}

static float RemovedFunction5() { return 1.0f; }

static bool RemovedFunction6(float x) { return x == 1.0f || x == 0.0f || x == 0.5f || x == 8.0f; }

static bool RemovedFunction7(float x) { return x == 0.0f || x == 1.0f || x == 0.5f || x == 0.707f; }

JumpData *CBotArea::GetJumpData() {
    if (jumpIndex < 0)
        return 0;
    return &s_JumpData[jumpIndex];
}

// Stand-in for ShrinkAreaMesh's body. Proven: the pool holds these four messages, in this order, and the surviving function
// only sets up its frame.
static void RemovedShrinkAreaMesh(const CVector3 &vertex) {
    static int unknown2570 = 0;
    DebugMsg("WARNING:: ShrinkAreaMesh - angle too acute at A* mesh vert %.2f, %.2f, %.2f!\n", vertex.x, vertex.y, vertex.z);
    if (unknown2570)
        DebugMsg("Add extra vertex to square off point!\n");
    DebugMsg("Capping shrink dist at %.2f, %.2f, %.2f\n", vertex.x, vertex.y, vertex.z);
    DebugMsg("Redundant vertex at %.2f, %.2f, %.2f\n ?", vertex.x, vertex.y, vertex.z);
}

void ShrinkAreaMesh() {
    // Opaque stack storage outside the eight-byte linkage area. Local types are unknown.
    unsigned char frameStorage[224 - 8];
}

static int nLink = 0;
static int nLinksAdded = 0;

void FindJumpConnections2() {
    static int bFindJumpLinks = 0;
    InitJumpPoints();
    if (!bFindJumpLinks)
        return;
    for (int i = 0; i < g_iNumPathFindingAreas; ++i) {
        nLinksAdded = 0;
        CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(i);
        int count = area->linkCount + area->borderVertexCount;
        for (unsigned char j = 0; j < count; ++j) {
            if (!area->IsEdgeConnected(j))
                FindMatchingXYEdge(area, j);
        }
    }
}

static inline float Height(const CVector3 &v) { return v.z; }

static inline void Vertex(CVector3 &point, int index) {
    point.Set(g_pAreaVertices[index].x, g_pAreaVertices[index].y, g_pAreaVertices[index].z);
}

void FindMatchingXYEdge(CAreaPathNode *area, int edge) {
    static float MAX_DIFF = 0.0001f;
    int count = area->linkCount + area->borderVertexCount;
    int v0 = area->vertexIndices[edge];
    int v1 = area->vertexIndices[(edge + 1) % count];
    CVector3 a, b;
    Vertex(a, v0);
    Vertex(b, v1);
    for (int i = 0; i < g_iNumPathFindingAreas; ++i) {
        CAreaPathNode *other = AIPathFinding::GetPathNodeByIndex(i);
        if (other == area)
            continue;
        int n = other->linkCount + other->borderVertexCount;
        for (unsigned char j = 0; j < n; ++j) {
            int v2 = other->vertexIndices[j];
            int v3 = other->vertexIndices[(j + 1) % n];
            if (v2 == v0 || v3 == v0 || v2 == v1 || v3 == v1)
                continue;
            CVector3 c, d;
            Vertex(c, v2);
            Vertex(d, v3);
            float ax = __builtin_fabsf(c.x - a.x);
            float ay = __builtin_fabsf(c.y - a.y);
            float cx = __builtin_fabsf(c.x - b.x);
            float cy = __builtin_fabsf(c.y - b.y);
            float dx = __builtin_fabsf(d.x - a.x);
            float dy = __builtin_fabsf(d.y - a.y);
            float bx = __builtin_fabsf(d.x - b.x);
            float by = __builtin_fabsf(d.y - b.y);
            if ((!(ax >= MAX_DIFF) && !(ay >= MAX_DIFF) && !(bx >= MAX_DIFF) && by < MAX_DIFF) ||
                (!(cx >= MAX_DIFF) && !(cy >= MAX_DIFF) && !(dx >= MAX_DIFF) && !(dy >= MAX_DIFF))) {
                float height = GetHeightDiff(a, b, c, d);
                SetJumpConnections2(height, area, other, edge);
            }
        }
    }
}

float GetHeightDiff(CVector3 &a, CVector3 &b, CVector3 &c, CVector3 &d) {
    return (a.z + b.z) * 0.5f - (c.z + d.z) * 0.5f;
}

static bool RemovedFunction8(float x) { return x == 0.01f || x == 0.5f; }

void SetJumpConnections2(float height, CAreaPathNode *from, CAreaPathNode *to, int edge) {
    static float MAX_JUMP_HEIGHT = 1.0f;
    if (!(height <= 0.0f)) {
        AddLink(from, edge, to, 3);
    } else if (!(__builtin_fabsf(height) >= MAX_JUMP_HEIGHT)) {
        AddLink(from, edge, to, 2);
    }
}

static inline void SetType(BPDLinkEdge *edge, unsigned short type) {
    edge->nodeAndType = (type << 14) | (edge->nodeAndType & 0x3fff);
}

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

int FindContainingArea(CVector3 &point) {
    int network = CAIAreaPathFinding::WhichNetwork(point);
    for (int i = 0; i < g_iNumPathFindingAreas; i++) {
        CAreaPathNode *node = AIPathFinding::GetPathNodeByIndex(i);
        if (node->network == network && node->ContainsPoint(point))
            return i;
    }
    return -1;
}

void SetJumpLinks(JumpData *jump) {
    CVector3 start(jump->start);
    CVector3 end(jump->point);
    CAreaPathNode *from = AIPathFinding::GetClosestPathNode(start, -1);
    CAreaPathNode *to = AIPathFinding::GetClosestPathNode(end, -1);
    if (!from->ContainsPoint(start))
        from = AIPathFinding::GetPathNodeByIndex(FindContainingArea(start));
    if (!to->ContainsPoint(end))
        to = AIPathFinding::GetPathNodeByIndex(FindContainingArea(end));
    int index = AIPathFinding::GetIndexByPathNode(from);
    GetBotArea(index)->jumpIndex = jump - s_JumpData;
    jump->startIndex = index;
    jump->destinationIndex = AIPathFinding::GetIndexByPathNode(to);
}

void InitJumpPoints() {
    static int bFindGapJumps = 1;
    for (int i = 0; i < g_iNumPathFindingAreas; ++i)
        GetBotArea(i)->jumpIndex = -1;
    s_nJumpPoints = 0;
    if (!bFindGapJumps)
        return;
    unsigned int i;
    for (i = 0; i < g_pNumTriggers; ++i) {
        TriggerObject &trigger = g_pTriggerObjects[i];
        if (strcmp(trigger.GetClassName(), "JumpFrom") == 0) {
            CVector3 position;
            trigger.GetPosition(position);
            s_JumpData[s_nJumpPoints].start = position;
            s_JumpPtID[s_nJumpPoints] = trigger.GetInt("ID");
            ++s_nJumpPoints;
        }
    }

    for (i = 0; i < g_pNumTriggers; ++i) {
        TriggerObject &trigger = g_pTriggerObjects[i];
        JumpData *jumps = s_JumpData;
        if (strcmp(trigger.GetClassName(), "JumpTo") == 0) {
            CVector3 position;
            trigger.GetPosition(position);
            int found = 0;
            int j = 0;
            int id = trigger.GetInt("ID");
            for (; j < s_nJumpPoints; ++j) {
                JumpData *entry = jumps + j;
                float distance = entry->start.DistanceSquaredXY(position);
                if (id == s_JumpPtID[j] && !(distance >= 100.0f)) {
                    jumps[j].point = position;
                    SetJumpLinks(entry);
                    found = 1;
                    break;
                }
            }
            if (!found)
                DebugMsg("Failed to find matching JumpFrom for JumpTo ID = %d at (%.2f, %.2f, %.2f)\n",
                         id, position.x, position.y, Height(position));
        }
    }
}

static int RemovedFunction9() {
    static int unknown258c = -1;
    return unknown258c;
}

void InitAreaEdges() {
    for (int i = 0; i < g_iNumAreaVertices; ++i) {
        CAreaEdge *edge = GetAreaEdge(i);
        edge->coverPoints = -1;
        edge->adjacent[1] = 0;
        edge->adjacent[0] = 0;
        edge->coverData = 0;
    }
    for (int i = 0; i < g_iNumPathFindingAreas; ++i) {
        CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(i);
        CalculateOpenRatio(area);
        int count = area->linkCount + area->borderVertexCount;
        for (unsigned char j = 0; j < count; ++j) {
            if (!area->IsEdgeConnected(j))
                SetupAreaEdge(area, area->vertexIndices[j], area->vertexIndices[(j + 1) % count]);
        }
    }
    for (int i = 0; i < g_iNumAreaVertices; ++i) {
        CAreaEdge *edge = GetAreaEdge(i);
        if (edge && edge->coverData)
            CalcCheckEdges(edge);
    }
}

void CalculateOpenRatio(CAreaPathNode *area) {
    int count = area->linkCount + area->borderVertexCount;
    float open = 0.0f;
    float closed = 0.0f;
    for (unsigned char i = 0; i < count; ++i) {
        int first = area->vertexIndices[i];
        int second = area->vertexIndices[(i + 1) % count];
        CVector3 a, b;
        a.Set(g_pAreaVertices[first].x, g_pAreaVertices[first].y, g_pAreaVertices[first].z);
        b.Set(g_pAreaVertices[second].x, g_pAreaVertices[second].y, g_pAreaVertices[second].z);
        float length = a.DistanceXY(b);
        if (area->IsEdgeConnected(i))
            open += length;
        else
            closed += length;
    }
    float fraction = open / (open + closed);
    GetBotArea(area)->openRatio = fraction;
}

static inline void Copy(CVector3 &out, const CVector3 &source) {
    out.x = source.x;
    out.y = source.y;
    out.z = source.z;
}

void SetupAreaEdge(CAreaPathNode *, int first, int second) {
    CAreaEdge *edge = GetAreaEdge(first);
    edge->coverData = 1;
    edge->vertex0 = first;
    edge->vertex1 = second;
    CVector3 start, end;
    int neighbor = FindAdjacentEdge(first, second, start, end);
    if (neighbor != -1)
        edge->adjacent[0] = GetAreaEdge(neighbor);
    else
        edge->adjacent[0] = 0;
    neighbor = FindAdjacentEdge(second, first, start, end);
    if (neighbor != -1)
        edge->adjacent[1] = GetAreaEdge(neighbor);
    else
        edge->adjacent[1] = 0;

    CVector3 a, b;
    Point(a, first);
    Point(b, second);
    CVector3 delta;
    Subtract(delta, b, a);
    CVector3 normal;
    normal.x = delta.y;
    normal.y = -delta.x;
    normal.z = 0.0f;
    float length = sqrtf(normal.LengthSquaredXY());
    if (length != 0.0f)
        normal *= 1.0f / length;
    Copy(edge->normal, normal);

    static float CheckDist = 4.0f;
    static float TestHeight[] = {0.8f, 1.4f, 2.0f};
    CVector3 middle;
    normal *= CheckDist;
    delta *= 0.5f;
    Add(middle, a, delta);

    CVector3 nearPoint, farPoint;
    Copy(nearPoint, middle);
    Add(farPoint, middle, normal);
    CVector3 from(nearPoint), to(farPoint);
    edge->coverPoints = 0;
    int i = 0;
    do {
        from.z = nearPoint.z + TestHeight[i];
        to.z = farPoint.z + TestHeight[i];
        if (!CAIFilterGlobal::CheckVisionLineToEnvironment(from, to, 0, 0))
            break;
        edge->coverPoints = i + 1;
        ++i;
    } while (i < 3);
}

static inline void Normalize(CVector3 &delta) {
    float length = sqrtf(delta.LengthSquared());
    if (length != 0.0f)
        delta *= 1.0f / length;
}

static inline void CrossWithXY(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = -(a.z * b.y);
    out.y = a.z * b.x;
    out.z = a.x * b.y - a.y * b.x;
}

static inline float DotXY(const CVector3 &a, const CVector3 &b) {
    return a.x * b.x + a.y * b.y;
}

void CalcCheckEdges(CAreaEdge *edge) {
    static int Sign = 1;
    static float CosAngle = 0.939f;
    CVector3 direction;
    edge->GetEdgeVector(direction);
    for (int i = 0; i < 2; ++i) {
        edge->checkEndpoint[i] = 0;
        if (edge->coverPoints <= 0)
            continue;
        CAreaEdge *neighbor = edge->adjacent[i];
        CVector3 other, normal;
        if (!neighbor)
            continue;
        neighbor->GetEdgeVector(other);
        other.z = 0.0f;
        CVector3 temp;
        CrossWithXY(temp, direction, other);
        normal.Set(temp.x, temp.y, temp.z);
        if (!(normal.z >= 0.0f))
            edge->checkEndpoint[i] = i == Sign;
        else
            edge->checkEndpoint[i] = i != Sign;
        if (edge->checkEndpoint[i]) {
            Normalize(direction);
            Normalize(other);
            if (!(DotXY(direction, other) <= CosAngle))
                edge->checkEndpoint[i] = 0;
        }
    }
}

static float s_BestScore = 0.0f;

int IsPointVisible(const CVector3 &from, const CVector3 &to) {
    static float HeightAdd = 1.4f;
    float bx = to.x;
    float by = to.y;
    float bz = to.z + HeightAdd;
    CVector3 a(from.x, from.y, from.z + HeightAdd);
    CVector3 b(bx, by, bz);
    return CAIFilterGlobal::CheckVisionLineToEnvironment(a, b, 0, 0) ^ 1;
}

static inline void Extend(CVector3 &point, const CVector3 &center, const CVector3 &end) {
    point.x = center.x + (end.x - center.x) * 1.5f;
    point.y = center.y + (end.y - center.y) * 1.5f;
    point.z = center.z + (end.z - center.z) * 1.5f;
}

int FindCover2(int areaIndex, const CVector3 &target, CBotObject *bot, sCoverData &cover) {
    CVector3 position;
    int found = 0;
    s_nVisChecks = 0;
    ((ISceneNode *)bot)->GetPosition(position);
    s_BestScore = 10000000.0f;
    s_CoverData.pathNode = -1;
    float minimum = bot->GetMinWeaponRange();
    float maximum = bot->GetMaxWeaponRange();
    int last = bot->cover.pathStep;
    g_FSearch.BeginSearch(areaIndex, 30.0f);
    short index;
    while (g_FSearch.GetNextArea(index)) {
        CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(index);
        int count = area->linkCount + area->borderVertexCount;
        for (int i = 0; i < count; ++i) {
            CAreaEdge *edge = GetCoverEdge(area->vertexIndices[i], area->vertexIndices[(i + 1) % count]);
            if (edge && edge->CalcCoverScore(index, target, position, bot, minimum, maximum, last))
                found = 1;
        }
    }
    if (found) {
        cover = s_CoverData;
        cover.edge->GetEdgePoints(cover.positions[1], cover.positions[3]);
        cover.edge->GetMidPoint(cover.positions[2]);
        CVector3 temp;
        Extend(temp, cover.positions[2], cover.positions[1]);
        cover.positions[0] = temp;
        Extend(temp, cover.positions[2], cover.positions[3]);
        cover.positions[4] = temp;
        cover.lengthSquared = cover.positions[1].DistanceSquared(cover.positions[3]);
    }
    return found;
}

int TeammateUsingCoverPoint(int index, CBotObject *bot) {
    int team = ((IMovingSceneNode *)bot)->GetTeam();
    if (g_bTeamDM) {
        for (int i = 0; i < g_NumBotsCreated; ++i) {
            CBotObject *other = g_BotMan.bots[i];
            if (bot != other && ((IMovingSceneNode *)other)->GetTeam() == team &&
                (other->combatMode == 1 || other->combatMode == 2) && other->cover.pathStep == index)
                return 1;
        }
    }
    return 0;
}

static inline float PointX(const CVector3 *point) { return point->x; }
static inline float PointY(const CVector3 *point) { return point->y; }

int CAreaEdge::CalcCoverScore(int areaIndex, const CVector3 &target, const CVector3 &position, CBotObject *bot,
                              float minimum, float maximum, int last) {
    if ((!checkEndpoint[0] && !checkEndpoint[1]) || coverPoints <= 0)
        return 0;
    CVector3 middle, delta;
    int found = 0;
    GetMidPoint(middle);
    Subtract(delta, target, middle);
    float length = sqrtf(delta.LengthSquared());
    if (length != 0.0f)
        delta *= 1.0f / length;
    static float MinCosAngle = 0.17f;
    static float CosAngleFactor = 25.0f;
    float facing = delta.x * normal.x + delta.y * normal.y;
    if (!(facing <= MinCosAngle)) {
        CVector3 ends[2];
        GetEdgePoints(ends[0], ends[1]);
        for (int i = 0; i < 2; ++i) {
            int vertex = i == 0 ? vertex0 : vertex1;
            if (!checkEndpoint[i] || vertex == last)
                continue;
            float range = target.DistanceXY(ends[i]);
            float distance = position.DistanceXY(ends[i]);
            float score = distance;
            if (!(range >= minimum))
                score += minimum - range;
            else if (!(range <= maximum))
                score += range - maximum;
            score -= (range - distance) * 0.5f;
            score -= facing * CosAngleFactor;
            DebugMsg("CalcCoverScore ( %.2f, %.2f ) = %.2f", PointX(ends + i), PointY(ends + i), score);
            if (!(score >= s_BestScore) && !TeammateUsingCoverPoint(vertex, bot)) {
                int visible = IsPointVisible(ends[i], target);
                ++s_nVisChecks;
                if (visible) {
                    DebugMsg("\t = Best");
                    s_BestScore = score;
                    s_CoverData.pathNode = areaIndex;
                    s_CoverData.edge = this;
                    s_CoverData.index = i == 0 ? 1 : 3;
                    s_CoverData.pathStep = vertex;
                    found = 1;
                }
            }
            DebugMsg("\n");
        }
    }
    return found;
}

int FindThreatPoints2(int areaIndex, float radius, CBotObject *bot) {
    g_FSearch.BeginSearch(areaIndex, radius);
    bot->threatCount = 0;
    CVector3 position;
    ((ISceneNode *)bot)->GetPosition(position);
    // Seed the first slot without incrementing the count.
    bot->threatPositions[bot->threatCount] = bot->enemyInView->position;
    short index;
    while (g_FSearch.GetNextArea(index)) {
        CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(index);
        int count = area->linkCount + area->borderVertexCount;
        for (int i = 0; i < count; ++i) {
            CAreaEdge *edge = GetCoverEdge(area->vertexIndices[i], area->vertexIndices[(i + 1) % count]);
            if (edge && edge->GetThreatPositions(bot) && bot->threatCount >= 5)
                return 1;
        }
    }
    return bot->threatCount > 0;
}

int CAreaEdge::GetThreatPositions(CBotObject *bot) {
    static float MIN_TP_DIST = 3.0f;
    CVector3 position, middle, delta;
    ((ISceneNode *)bot)->GetPosition(position);
    if (!checkEndpoint[0] && !checkEndpoint[1])
        return 0;
    GetMidPoint(middle);
    int found = 0;
    Subtract(delta, position, middle);
    if (!(delta.x * normal.x + delta.y * normal.y <= 0.0f)) {
        CVector3 ends[2];
        GetEdgePoints(ends[0], ends[1]);
        for (int i = 0; i < 2; ++i) {
            if (checkEndpoint[i] && bot->threatCount < 5 &&
                !(position.DistanceSquaredXY(ends[i]) <= MIN_TP_DIST * MIN_TP_DIST) &&
                IsPointVisible(position, ends[i])) {
                bot->threatPositions[bot->threatCount++] = ends[i];
                found = 1;
            }
        }
    }
    return found;
}
