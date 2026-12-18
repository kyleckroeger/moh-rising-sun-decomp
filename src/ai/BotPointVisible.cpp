// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"
#include "AIFilterGlobal.h"

#if defined(DECOMP_COMPARE)
int IsPointVisible(const CVector3 &from, const CVector3 &to) {
    static float HeightAdd = 1.4f;
    CVector3 a(from.x, from.y, from.z + HeightAdd);
    CVector3 b(to.x, to.y, to.z + HeightAdd);
    return !CAIFilterGlobal::CheckVisionLineToEnvironment(a, b, 0, 0);
}
#endif
