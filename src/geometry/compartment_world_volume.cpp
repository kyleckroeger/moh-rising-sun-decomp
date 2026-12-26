// Fragment of compartment.cpp: the world bounding volume is the local one.
#include "Compartment.h"

IVolume *CCompartment::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    return GetLocalBoundingVolume(type);
}
