// AI-assisted runtime collision record. See docs/Collision.md.
#ifndef GAME_CHARACTER_COLLISION_BOX_H
#define GAME_CHARACTER_COLLISION_BOX_H
#include "Box.h"

namespace EALA {
namespace Character {
// The serialized record is 17 words plus a string. GetVolumeBox reads
// the first 15 floats. See CharacterCollisionData.h for the stream view.
class CollisionBox {
  public:
    float extent[3], right[3], front[3], up[3], center[3];
    int priority, feature;
    const char *jointName;
    int nameLength;
    CVolBox GetVolumeBox() const;
};
typedef char CollisionBoxSizeCheck[sizeof(CollisionBox) == 76 ? 1 : -1];
} // namespace Character
} // namespace EALA
#endif
