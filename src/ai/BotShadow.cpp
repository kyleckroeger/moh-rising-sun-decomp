// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

static inline void Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

float InsideShadow2(CVector3 &point, CVector3 &start, CVector3 &edge) {
    CVector3 delta;
    Subtract(delta, point, start);
    CVector3 normal, temp;
    Cross(temp, delta, edge);
    normal.Set(temp.x, temp.y, temp.z);
    return normal.z;
}
