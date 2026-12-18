// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

IVolume *CBotObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return localVolumeType3;
    case 0:
        return localVolumeType0;
    case 1:
        return (IVolume *)localVolumeType1;
    case 2:
        return (IVolume *)localVolumeType2;
    case 4:
        return 0;
    }
    return 0;
}

IVolume *CBotObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return worldVolumeType3;
    case 0:
        return worldVolumeType0;
    case 1:
        return (IVolume *)worldVolumeType1;
    case 2:
        return (IVolume *)worldVolumeType2;
    case 4:
        return 0;
    }
    return 0;
}
