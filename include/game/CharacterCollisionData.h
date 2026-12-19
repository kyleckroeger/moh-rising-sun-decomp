// AI-assisted GR8E69 collision stream view. See docs/Animation.md.
#ifndef GAME_CHARACTER_COLLISION_DATA_H
#define GAME_CHARACTER_COLLISION_DATA_H
#include "CharacterOperationBase.h"

namespace EALA {
namespace Character {
class CollisionData {
  public:
    unsigned short unknown_00;
    unsigned char count;
    struct Entry {
        unsigned int words[17];
        SerializedString name;
    } entries[1]; // Variable-length tail.

    static unsigned int size_of(unsigned char);
    void DoSerialize(Serialize::Any &);
};
}
}
#endif
