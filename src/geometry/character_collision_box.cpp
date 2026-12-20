// AI-assisted GR8E69 reconstruction. See docs/Collision.md.
#include "CharacterCollisionBox.h"
#include "BoxSetters.h"
namespace EALA {
namespace Character {
CVolBox CollisionBox::GetVolumeBox() const {
    CVolBox box;
    box.SetCenter(CVector3(center[0], center[1], center[2]));
    box.SetBasis(CVector3(right[0], right[1], right[2]), CVector3(front[0], front[1], front[2]),
                 CVector3(up[0], up[1], up[2]));
    box.SetWidth(extent[0]);
    box.SetDepth(extent[1]);
    box.SetHeight(extent[2] * 0.5f);
    return box;
}

} // namespace Character
} // namespace EALA
