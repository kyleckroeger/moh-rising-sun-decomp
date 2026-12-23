// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"
#include "AIFilterGlobal.h"

int IsPointVisible(const CVector3 &from, const CVector3 &to) {
    static float HeightAdd = 1.4f;
    float bx = to.x;
    float by = to.y;
    float bz = to.z + HeightAdd;
    CVector3 a(from.x, from.y, from.z + HeightAdd);
    CVector3 b(bx, by, bz);
    return CAIFilterGlobal::CheckVisionLineToEnvironment(a, b, 0, 0) ^ 1;
}
