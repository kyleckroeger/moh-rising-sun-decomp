// AI-assisted reconstruction from GR8E69. Frontline references and changes in docs/research/frontline-schedules.md.
#include "Compartment.h"

#ifdef DECOMP_COMPARE
int CCompartment::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    if (type != 5)
        return (int)&collisionVolume;
    const CCDBObject *volume = &detailVolume;
    if (volume->database)
        return (int)volume;
    return 0;
}
#endif
