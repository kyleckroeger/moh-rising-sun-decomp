// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AIModuleConstruction.h"

CAILocomotion::CAILocomotion(CAIPhysics *movement, CAITargeting *aim, BSObject *script)
    : physics(movement), targeting(aim), object(script), walkType(0), updateTime(0.0f),
      field_44(0), teleportPending(0) {
    for (int i = 4; i >= 0; --i) methods[i] = 0;
}
