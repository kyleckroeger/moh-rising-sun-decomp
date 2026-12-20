// Codex-assisted adaptation from Frontline src/game/anim_obj.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "SceneObjects.h"
#include "BasisRotation.h"

void CAnimObject::Yaw(float angle) {
    RotateYaw(transform, angle);
    float heading = yaw + angle;
    float lower = -3.1415927f;
    float upper = 3.1415927f;
    if (!(heading <= upper)) {
        do {
            heading -= 6.2831855f;
        } while (heading > upper);
    }
    if (!(heading >= lower)) {
        do {
            heading += 6.2831855f;
        } while (heading < lower);
    }
    yaw = heading;
}
