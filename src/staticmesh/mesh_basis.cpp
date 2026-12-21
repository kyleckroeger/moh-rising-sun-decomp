// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "StaticMesh.h"
static const float kLimit = 3.402823466e+38F;
template <class T> T min(T, T);
template <class T> T max(T, T);

void CStaticMesh::GetBasis(CVector3 &right, CVector3 &up, CVector3 &front) const {
    struct Bounds {
        float x, y, z, padding;
    };
    // Missing parts supply neutral extrema for the union of the two boxes.
    Bounds min0, max0, min1, max1;
    if (mesh->part0) {
        const StaticMeshPart *part = mesh->part0;
        Bounds &firstMinimum = min0;
        firstMinimum.x = part->boxMin.x;
        firstMinimum.y = part->boxMin.y;
        firstMinimum.z = part->boxMin.z;
        max0.x = part->boxMax.x;
        max0.y = part->boxMax.y;
        max0.z = part->boxMax.z;
    } else {
        min0.x = kLimit;
        min0.y = kLimit;
        min0.z = kLimit;
        max0.x = -kLimit;
        max0.y = -kLimit;
        max0.z = -kLimit;
    }
    if (mesh->part1) {
        const StaticMeshPart *part = mesh->part1;
        min1.x = part->boxMin.x;
        min1.y = part->boxMin.y;
        min1.z = part->boxMin.z;
        max1.x = part->boxMax.x;
        max1.y = part->boxMax.y;
        max1.z = part->boxMax.z;
    } else {
        min1.x = kLimit;
        min1.y = kLimit;
        min1.z = kLimit;
        max1.x = -kLimit;
        max1.y = -kLimit;
        max1.z = -kLimit;
    }
    CVector3 low, high;
    low.x = min(min0.x, min1.x);
    low.y = min(min0.y, min1.y);
    low.z = min(min0.z, min1.z);
    high.x = max(max0.x, max1.x);
    high.y = max(max0.y, max1.y);
    high.z = max(max0.z, max1.z);
    right.Zero();
    up.Zero();
    front.Zero();
    CVector3 half((high.x - low.x) * 0.5f, (high.y - low.y) * 0.5f, (high.z - low.z) * 0.5f);
    right.x = half.x;
    up.y = half.y;
    front.z = half.z;
}
