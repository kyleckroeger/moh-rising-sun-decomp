// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"

void CSoldierObject::SetHelmetOffset(const CVector3 &) {
    GetAttachPoint("head");
}
