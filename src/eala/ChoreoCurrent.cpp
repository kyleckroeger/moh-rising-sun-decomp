// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "ChoreoContext.h"

namespace EALA {
namespace Character {

Choreographer *Choreographer::Current() {
    return choreoStack[choreoStackCount - 1];
}

} // namespace Character
} // namespace EALA
