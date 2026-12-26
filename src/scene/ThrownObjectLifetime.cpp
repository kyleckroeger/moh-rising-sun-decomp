// AI-assisted GR8E69 reconstruction. See docs/SceneObjects.md.
#include "Thrown.h"

CThrownObject::CThrownObject() {
    bits.deleted = 0;
    bits.marked = 0;
    definition = 0;
    rollOrientation.x = 0.0f;
    rollOrientation.y = 0.0f;
    rollOrientation.z = 0.0f;
    rollOrientation.w = 1.0f;
    drawArgument = 0;
}

CThrownObject::~CThrownObject() {}
