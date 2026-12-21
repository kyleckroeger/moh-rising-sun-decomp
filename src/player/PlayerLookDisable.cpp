// AI-assisted reconstruction from GR8E69. See docs/PlayerObject.md.
#include "CameraShake.h"

void CPlayerObject::LookAtTarget::Disable() {
    active = 0;
    link.Unlink();
    subject = 0;
}
