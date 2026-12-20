// AI-assisted GR8E69 reconstruction. See docs/Collision.md.
#include "AnimatedVolume.h"
#include "Box.h"
#include "SceneObjects.h"
extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new[](unsigned int n, const char *label) {
    return DWI_alloc(label, n, 1024);
}

namespace EALA {
namespace Character {
class Skeleton {
  public:
    int FindJoint(const char *) const;
};
class CollisionBox {
  public:
    unsigned int words[17];
    const char *jointName;
    int nameLength;
    CVolBox GetVolumeBox() const;
};
struct CollisionData {
    unsigned short unknown;
    unsigned char count;
    unsigned int GetCount() const { return count; }
    CollisionBox entries[1];
    const CollisionBox &GetBox(unsigned char i) const { return entries[i]; }
};
} // namespace Character
} // namespace EALA
static inline void Copy(CMatrix &out, const CMatrix &src) {
    out = src;
}
void CAnimatedVolume::TransformSubVols(const CMatrix *joints, unsigned int, const CMatrix &world) {
    CMatrix transform;
    transform = world;
    if (data) {
        if (!subVolumes || subVolumeCount != data->count) {
            if (subVolumes) {
                delete[] subVolumes;
            }
            subVolumes = new ("source/volume/animated_volume.cpp:74") CVolBox[data->count];
            subVolumeCount = data->count;
        }
        for (int i = 0; i < (int)data->GetCount(); ++i) {
            int joint =
                ((EALA::Character::Skeleton *)unknown_30->skeleton)->FindJoint(data->GetBox(i).jointName);
            CMatrix matrix;
            Copy(matrix, joints[joint]);
            matrix.TibToMOHFL();
            CVolBox local;
            local.TransformedCopy(data->GetBox(i).GetVolumeBox(), matrix);
            subVolumes[i].TransformedCopy(local, transform);
        }
    }
    collisionFlag = 1;
}
