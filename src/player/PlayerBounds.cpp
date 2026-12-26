// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md.
#include "CameraShake.h"
IVolume *CPlayerObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return localBox;
    case 0:
    case 1:
    case 2:
        return (IVolume *)&localCapsule;
    case 4:
        return 0;
    default:
        return 0;
    }
}
IVolume *CPlayerObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return worldBox;
    case 0:
    case 1:
    case 2:
        return (IVolume *)&worldCapsule;
    case 4:
        return 0;
    default:
        return 0;
    }
}
