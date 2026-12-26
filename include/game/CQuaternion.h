#ifndef GAME_CQUATERNION_H
#define GAME_CQUATERNION_H

// AI-assisted reconstruction; see docs/Geometry.md. Storage names are descriptive.
#include "CMatrix.h"

class CMatrix;
class CQuaternion {
public:
    void SetFromMatrix(const CMatrix &);
    float w, x, y, z;

    CQuaternion() {}
    CQuaternion(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}

    void Set(float x, float y, float z, float w);
    void Normalize();
    void GetMatrix(CMatrix&) const;
    void SetFromEuler(float, float, float);
    void Slerp(CQuaternion, CQuaternion, float);
    void Multiply(CQuaternion);
    void Rotate(CVector3 &, const CVector3 &);
};

typedef char CQuaternionStorageSizeCheck[sizeof(CQuaternion) == 16 ? 1 : -1];

#endif
