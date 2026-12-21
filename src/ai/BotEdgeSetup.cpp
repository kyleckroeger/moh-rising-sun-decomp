// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotEdgeGeometry.h"

extern "C" float sqrtf(float);
CAreaEdge *GetAreaEdge(int);
int FindAdjacentEdge(int, int, CVector3 &, CVector3 &);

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
