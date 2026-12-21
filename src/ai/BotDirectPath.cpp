// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "CLine2.h"

bool DirectPath(CAreaPathNode *, CLine2 &);

int CBotObject::DirectPathOK(const CVector3 &target) {
    CVector3 origin;
    ((ISceneNode *)this)->GetPosition(origin);
    CVector2 a, b;
    a.Set(origin.x, origin.y);
    b.Set(target.x, target.y);
    CLine2 line(a, b);
    CVector3 offset;
    offset.Zero();
    CAreaPathNode *node = (CAreaPathNode *)GetCurrentPathNode();
    int result;
    if (!node)
        result = 0;
    else
        result = DirectPath(node, line);
    return result;
}
