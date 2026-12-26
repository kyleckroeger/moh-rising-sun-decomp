// The boxes on a character's joints, as they lie in the level file and in memory. See docs/Animation.md and
// docs/Collision.md. The classes are named by the symbols; member names are inferred from their use.
#ifndef GAME_LOCATION_COLLISION_H
#define GAME_LOCATION_COLLISION_H
#include "Box.h"
#include "CharacterTask.h"

namespace Serialize {
class Any;
}

namespace EALA {
namespace Character {
class CollisionBox {
  public:
    float extent[3], right[3], front[3], up[3], center[3];
    int priority, feature;
    SerializedString joint; // +0x44
    CVolBox GetVolumeBox() const;
};
typedef char CollisionBoxSizeCheck[sizeof(CollisionBox) == 76 ? 1 : -1];

class CollisionData {
  public:
    unsigned short unknown_00;
    unsigned char count;
    CollisionBox boxes[1]; // Variable-length tail.

    unsigned int GetCount() const { return count; }
    const CollisionBox &GetBox(unsigned char i) const { return boxes[i]; }
    static unsigned int size_of(unsigned char count);
    void DoSerialize(Serialize::Any &stream);
};
} // namespace Character
} // namespace EALA
#endif
