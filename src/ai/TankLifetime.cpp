// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AIObjectConstruction.h"

CAITankObject::CAITankObject(void *owner) : CAIObject(((CAIFilterObject *)owner)->scriptObject) {
    filter = (CAIFilterObject *)owner;
    targetMatchCount = 0;
}

CAITankObject::~CAITankObject() {}
