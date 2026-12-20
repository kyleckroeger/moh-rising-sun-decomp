// Codex-assisted adaptation from Frontline src/game/player.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "CameraShake.h"
#include "BasisRotation.h"

void CPlayerObject::Yaw(float angle) {
    RotateYaw(localToWorld, angle);
    yaw += angle;
}
