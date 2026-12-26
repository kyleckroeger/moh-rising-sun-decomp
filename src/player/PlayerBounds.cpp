// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md.
#include "CameraShake.h"
IVolume *CPlayerObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return (IVolume *)localBox;
    case 0:
    case 1:
    case 2:
        return (IVolume *)localVolume;
    case 4:
        return 0;
    default:
        return 0;
    }
}
IVolume *CPlayerObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return (IVolume *)worldBox;
    case 0:
    case 1:
    case 2:
        return (IVolume *)worldVolume;
    case 4:
        return 0;
    default:
        return 0;
    }
}
