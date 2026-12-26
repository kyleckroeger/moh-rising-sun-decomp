// Fragment of collisionvolume.cpp: the constructor repeats the
// matrix class check.
#include "CollisionVolume.h"

CCollisionVolume::CCollisionVolume() {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    volume = 0;
}

