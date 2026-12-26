// AI-assisted reconstruction from GR8E69; see docs/Bullets.md.
#include "Bullet.h"
IVolume *CThrownBullet::GetLocalBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&localVolume; }
IVolume *CThrownBullet::GetWorldBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&worldVolume; }
