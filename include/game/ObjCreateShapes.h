// AI-assisted GR8E69 reconstruction with Frontline as a semantic reference.
#ifndef GAME_OBJ_CREATE_SHAPES_H
#define GAME_OBJ_CREATE_SHAPES_H
#include "SceneObjects.h"
#include "BoxSetters.h"
#include "ObjCreate.h"

class CStaticMesh {
  public:
    void GetBasis(CVector3 &, CVector3 &, CVector3 &) const;
    void GetCenter(CVector3 &) const;
};
class CStaticObjectFactory {
  public:
    static CStaticObject *AllocateStaticObject(int, int, PickupInfo *);
};
void *AllocateBoxVolume();

static inline float Length(const CVector3 &v) {
    float sum = v.x * v.x + v.y * v.y;
    sum += v.z * v.z;
    return sqrtf(sum);
}
static inline void Normalize(CVector3 &v) {
    float length = Length(v);
    if (length != 0.0f) {
        float scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    }
}

#endif
