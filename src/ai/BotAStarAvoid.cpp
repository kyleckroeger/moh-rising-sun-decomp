// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "CLine2.h"

extern "C" float sqrtf(float);
bool DirectPath(CAreaPathNode *, CLine2 &);

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

void CBotObject::AStarAvoid(CVector3 &direction) {
    static float AvoidRadius = 5.0f;
    CVector3 grenade, origin;
    ((ISceneNode *)this)->GetPosition(origin);
    grenade = grenadePosition;
    CVector3 delta;
    Subtract(delta, grenade, origin);
    CVector3 side(-direction.y, direction.x, 0.0f);
    float length = sqrtf(side.LengthSquared());
    if (length != 0.0f)
        side *= 1.0f / length;

    CVector3 offset;
    offset.Set(side.x * AvoidRadius, side.y * AvoidRadius, side.z * AvoidRadius);
    CVector3 left, right;
    Add(left, grenade, offset);
    Subtract(right, grenade, offset);
    CVector3 unused;
    unused.Zero();
    CAreaPathNode *node = (CAreaPathNode *)GetCurrentPathNode();
    CVector2 a, b;
    a.Set(origin.x, origin.y);
    b.Set(left.x, left.y);
    CLine2 line(a, b);
    bool leftOK = DirectPath(node, line);
    line.end.Set(right.x, right.y);
    bool rightOK = DirectPath(node, line);
    int moveLeft = 1;
    if (!leftOK)
        moveLeft = 0;
    if ((rightOK && !moveLeft) || (!rightOK && moveLeft))
        avoidanceSide = leftOK ? 1 : -1;
}
