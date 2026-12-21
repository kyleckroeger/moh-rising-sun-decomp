// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "AimModifier.h"
namespace EALA {
namespace Character {
AimModifier::AimModifier(Client *c)
    : enabled(0), reset(0), active(0), firstJoint(-1), lastJoint(-1), targetJoint(-1), speed(0.0f),
      weight(0.0f), halfCos(0.0f), halfSin(0.0f), damping(0.9f), client(c) {}
void AimModifier::SetEnabled(bool value) {
    enabled = value;
    active = 0;
    if (!enabled) {
        reset = 1;
        weight = 1.0f;
    }
}
} // namespace Character
} // namespace EALA
