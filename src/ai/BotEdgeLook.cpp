// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotEdgeGeometry.h"

extern "C" float sqrtf(float);
extern int bLookBehind;
CAreaEdge *GetCoverEdge(int);
float InsideShadow2(CVector3 &, CVector3 &, CVector3 &);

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
