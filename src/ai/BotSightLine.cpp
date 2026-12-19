// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "AIFilterGlobal.h"

int CBotObject::IsPointVisible(CVector3 *a, CVector3 *b) {
    // GR8E69 flips just the low bit of the collision result.
    return CAIFilterGlobal::CheckVisionLineToEnvironment(*a, *b, (ISceneNode *)this, 0) ^ 1;
}
