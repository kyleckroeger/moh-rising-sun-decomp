// AI-assisted reconstruction from GR8E69; see docs/Bullets.md.
#include "Bullet.h"
IVolume *CProjectileBullet::GetLocalBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&localVolume; }
IVolume *CProjectileBullet::GetWorldBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&worldVolume; }
