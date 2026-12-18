// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"

#if defined(DECOMP_COMPARE)
namespace EALA {
namespace Character {

Choreographer::Choreographer(ChoreographerClient *owner)
    : client(owner), opcodeHandler(0), unknown_14(0), poseModifiers(0) {}

} // namespace Character
} // namespace EALA
#endif
