// AI-assisted reconstruction from GR8E69. Frontline references and changes in docs/research/frontline-schedules.md.
#include "Compartment.h"

// A compartment without a detail database reports no detail volume. Helper name inferred.
static inline const CCDBObject *LoadedVolume(const CCDBObject *volume) {
    if (!volume->database)
        return 0;
    return volume;
}

IVolume *CCompartment::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    if (type == 5)
        return (IVolume *)LoadedVolume(&detailVolume);
    return (IVolume *)&collisionVolume;
}
