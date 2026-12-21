// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AIObjectConstruction.h"

CAIPlayerObject::CAIPlayerObject(void *owner)
    : CAIObject(((CAIFilterObject *)owner)->scriptObject) {
    filter = (CAIFilterObject *)owner;
    nextFieldOfViewCheck = 0.0f;
}

CAIPlayerObject::~CAIPlayerObject() {}
