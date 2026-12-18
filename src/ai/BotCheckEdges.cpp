// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"

extern "C" float sqrtf(float);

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
