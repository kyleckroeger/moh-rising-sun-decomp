// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"

#if defined(DECOMP_COMPARE)
namespace EALA {
namespace Character {

Resource::Pointer<Task> Transition::Create(Task *parent, Pointer<Task> from, Pointer<Task> to, float time) {
    return new Transition(parent, from, to, time);
}

} // namespace Character
} // namespace EALA
#endif
