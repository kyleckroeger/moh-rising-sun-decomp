// AI-assisted GR8E69 reconstruction. See docs/Geometry.md.
#include "CLine2.h"

int CLine2::IsDegenerate() const {
    CVector2 direction;
    direction.Set(end.x - start.x, end.y - start.y);
    return direction.x == 0 && direction.y == 0;
}
